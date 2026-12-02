include_guard(GLOBAL)

set(WIO_VERSION_SOURCE "${CMAKE_SOURCE_DIR}/tools/wio-version/main.wio")
set(WIO_VERSION_DIR "${CMAKE_BINARY_DIR}/tools/wio-version/$<CONFIG>")
set(WIO_VERSION_EXECUTABLE "${WIO_VERSION_DIR}/wio-version${CMAKE_EXECUTABLE_SUFFIX}")
file(GLOB_RECURSE WIO_VERSION_STD_DEPENDENCIES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/std/*.wio")
file(GLOB_RECURSE WIO_VERSION_HEADER_DEPENDENCIES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/runtime/include/*.h")
set(WIO_VERSION_LINK_ARGS)
if(WIN32)
    list(APPEND WIO_VERSION_LINK_ARGS -static -lws2_32 -lshell32 -lpsapi -Wa,-mbig-obj)
else()
    list(APPEND WIO_VERSION_LINK_ARGS -pthread)
endif()

add_custom_command(
    OUTPUT "${WIO_VERSION_EXECUTABLE}"
    BYPRODUCTS "${WIO_VERSION_DIR}/main.wio" "${WIO_VERSION_DIR}/main.wio.cpp"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${WIO_VERSION_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${WIO_VERSION_SOURCE}" "${WIO_VERSION_DIR}/main.wio"
    COMMAND ${CMAKE_COMMAND} -E env "WIO_ROOT=${CMAKE_SOURCE_DIR}"
        $<TARGET_FILE:wio_app> "${WIO_VERSION_DIR}/main.wio" --emit-cpp
        --include-dir "${CMAKE_SOURCE_DIR}/tools/wio-version"
    COMMAND ${WIO_BACKEND_CXX_COMPILER} -std=c++20 -O2 -ffp-contract=off
        "${WIO_VERSION_DIR}/main.wio.cpp"
        "-I${CMAKE_SOURCE_DIR}/runtime/include" "-I${CMAKE_SOURCE_DIR}/sdk/include"
        "-I${CMAKE_SOURCE_DIR}/tools/wio-version"
        "${WIO_BACKEND_RUNTIME_LIBRARY}" ${WIO_VERSION_LINK_ARGS} -o "${WIO_VERSION_EXECUTABLE}"
    DEPENDS wio_app wio_runtime_backend "${WIO_VERSION_SOURCE}"
        "${CMAKE_SOURCE_DIR}/tools/wio-version/version_paths.h"
        ${WIO_VERSION_STD_DEPENDENCIES} ${WIO_VERSION_HEADER_DEPENDENCIES}
    COMMENT "Building Wio-written release version manager..."
    VERBATIM
)
add_custom_target(wio_version DEPENDS "${WIO_VERSION_EXECUTABLE}"
    SOURCES "${WIO_VERSION_SOURCE}" "${CMAKE_SOURCE_DIR}/tools/wio-version/targets.json"
        "${CMAKE_SOURCE_DIR}/tools/wio-version/version_paths.h"
        "${CMAKE_SOURCE_DIR}/tools/wio-version/wio.makewio"
        "${CMAKE_SOURCE_DIR}/tools/wio-version/README.md")
set_target_properties(wio_version PROPERTIES FOLDER "tools")
install(PROGRAMS "${WIO_VERSION_EXECUTABLE}" TYPE BIN OPTIONAL)
install(DIRECTORY "${CMAKE_SOURCE_DIR}/tools/wio-version/" DESTINATION tools/wio-version
    PATTERN ".wio-build" EXCLUDE PATTERN "*.wio.cpp" EXCLUDE)
