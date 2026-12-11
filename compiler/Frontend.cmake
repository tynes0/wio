# Buildable frontend stages: none depends on the driver, WIR, VM, native
# runtime, bytecode compiler, or a generated-code C++ toolchain.
add_library(wio_source INTERFACE)
target_compile_features(wio_source INTERFACE cxx_std_20)
target_include_directories(wio_source INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_sources(wio_source INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/wio/common/location.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/wio/common/build_target.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/wio/common/source_module.h")

function(wio_frontend_stage target)
    add_library(${target} STATIC ${ARGN})
    target_link_libraries(${target} PUBLIC wio_source)
    target_compile_definitions(${target} PRIVATE WIO_BUILD _CRT_SECURE_NO_WARNINGS)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
    set_target_properties(${target} PROPERTIES FOLDER "compiler/frontend")
    set(WIO_FRONTEND_SOURCES ${WIO_FRONTEND_SOURCES} ${ARGN} PARENT_SCOPE)
endfunction()

set(frontend_src "${CMAKE_CURRENT_SOURCE_DIR}/src/wio_compiler")
wio_frontend_stage(wio_common
    "${frontend_src}/common/pack_binding.cpp"
    "${frontend_src}/common/utility.cpp"
    "${frontend_src}/common/filesystem/filesystem.cpp")
target_link_libraries(wio_common PUBLIC dtlog)

wio_frontend_stage(wio_diagnostics "${frontend_src}/common/logger.cpp")
target_link_libraries(wio_diagnostics PUBLIC wio_common)

wio_frontend_stage(wio_lexer "${frontend_src}/lexer/token.cpp" "${frontend_src}/lexer/lexer.cpp")
target_link_libraries(wio_lexer PUBLIC wio_diagnostics)

# The annotated AST uses these value/symbol types. The legacy C++ spelling
# helpers are shared semantic naming, not a dependency on the backend target.
wio_frontend_stage(wio_semantic_model
    "${frontend_src}/sema/type.cpp" "${frontend_src}/sema/type_context.cpp"
    "${frontend_src}/sema/scope.cpp"
    "${frontend_src}/codegen/mangler.cpp" "${frontend_src}/codegen/cpp_identifier.cpp")
target_link_libraries(wio_semantic_model PUBLIC wio_common frenum)

file(GLOB frontend_ast CONFIGURE_DEPENDS "${frontend_src}/ast/*.cpp")
wio_frontend_stage(wio_ast ${frontend_ast})
target_link_libraries(wio_ast PUBLIC wio_semantic_model wio_lexer)

wio_frontend_stage(wio_parser "${frontend_src}/parser/parser.cpp")
target_link_libraries(wio_parser PUBLIC wio_ast)

file(GLOB_RECURSE frontend_sema CONFIGURE_DEPENDS
    "${frontend_src}/sema/*.cpp" "${frontend_src}/sema/*.inl" "${frontend_src}/sema/*.h")
list(REMOVE_ITEM frontend_sema "${frontend_src}/sema/type.cpp"
    "${frontend_src}/sema/type_context.cpp" "${frontend_src}/sema/scope.cpp")
wio_frontend_stage(wio_sema ${frontend_sema})
target_link_libraries(wio_sema PUBLIC wio_ast wio_diagnostics coco)

add_library(wio_path_support INTERFACE)
target_include_directories(wio_path_support INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../libs/wio-paths/include")
target_sources(wio_path_support INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/../libs/wio-paths/include/wio/physical_path.h")
wio_frontend_stage(wio_source_packages "${frontend_src}/frontend/source_packages.cpp")
target_link_libraries(wio_source_packages PUBLIC wio_common wio_path_support)

wio_frontend_stage(wio_frontend "${frontend_src}/frontend/session.cpp")
target_link_libraries(wio_frontend PUBLIC wio_parser wio_sema wio_source_packages)
add_library(wio::frontend ALIAS wio_frontend)

# Keep this graph closed. A later accidental PUBLIC driver/backend dependency
# must fail configure, not silently make analysis-only consumers link the VM.
set(frontend_allowed wio_source wio_common wio_diagnostics wio_lexer wio_semantic_model
    wio_ast wio_parser wio_sema wio_path_support wio_source_packages wio_frontend dtlog frenum coco)
foreach(frontend_target IN LISTS frontend_allowed)
    foreach(frontend_property IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(frontend_dependencies ${frontend_target} ${frontend_property})
        if(NOT frontend_dependencies)
            continue()
        endif()
        foreach(frontend_dependency IN LISTS frontend_dependencies)
            if(NOT frontend_dependency IN_LIST frontend_allowed)
                message(FATAL_ERROR "Unexpected frontend dependency: ${frontend_target} -> ${frontend_dependency}")
            endif()
        endforeach()
    endforeach()
endforeach()

# Keep owned public headers visible in generated solutions.
foreach(stage IN ITEMS ast lexer parser sema frontend)
    file(GLOB stage_headers CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/include/wio/${stage}/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/include/wio/${stage}/*.def")
    target_sources(wio_${stage} PRIVATE ${stage_headers})
endforeach()

list(REMOVE_ITEM WIO_SOURCES ${WIO_FRONTEND_SOURCES})
list(FILTER WIO_HEADERS EXCLUDE REGEX "/wio/(ast|lexer|parser|sema|frontend)/")

if(BUILD_TESTING)
    add_executable(wio_source_packages_api_test "${CMAKE_SOURCE_DIR}/tests/source_packages_api_test.cpp")
    target_link_libraries(wio_source_packages_api_test PRIVATE wio_source_packages)
    set_target_properties(wio_source_packages_api_test PROPERTIES FOLDER "tests/frontend")
    add_test(NAME wio_source_packages_api COMMAND wio_source_packages_api_test "${CMAKE_BINARY_DIR}/package-api")
    set_tests_properties(wio_source_packages_api PROPERTIES TIMEOUT 30 LABELS "frontend;packages;imports;isolation")

    add_executable(wio_frontend_api_test "${CMAKE_SOURCE_DIR}/tests/frontend_api_test.cpp")
    target_link_libraries(wio_frontend_api_test PRIVATE wio_frontend)
    if(NOT WIN32)
        target_link_libraries(wio_frontend_api_test PRIVATE pthread)
    endif()
    set_target_properties(wio_frontend_api_test PROPERTIES FOLDER "tests/frontend")
    add_test(NAME wio_frontend_api COMMAND wio_frontend_api_test)
    set_tests_properties(wio_frontend_api PROPERTIES TIMEOUT 60 LABELS "frontend;semantic;diagnostics;isolation")
endif()
