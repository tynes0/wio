set(driver_src "${CMAKE_CURRENT_SOURCE_DIR}/src/wio_compiler")
set(WIO_DRIVER_SOURCES
    "${driver_src}/driver/native_compiler.cpp"
    "${driver_src}/driver/native_process.cpp"
    "${driver_src}/driver/native_diagnostics.cpp"
    "${driver_src}/common/filesystem/backend_workspace.cpp"
    "${driver_src}/codegen/native_adapter_cache.cpp"
    "${driver_src}/codegen/native_cpp_cache_policy.cpp"
    "${driver_src}/codegen/native_dependency_snapshot.cpp")
add_library(wio_native_driver STATIC ${WIO_DRIVER_SOURCES})
target_link_libraries(wio_native_driver PUBLIC wio_common wio_hash_support coco)
if(WIN32)
    target_link_libraries(wio_native_driver PUBLIC bcrypt)
endif()
target_compile_definitions(wio_native_driver PRIVATE WIO_BUILD _CRT_SECURE_NO_WARNINGS)
add_library(wio::native_driver ALIAS wio_native_driver)

if(BUILD_TESTING)
    add_executable(wio_native_driver_quoting_test "${CMAKE_SOURCE_DIR}/tests/native_driver_quoting_test.cpp")
    target_include_directories(wio_native_driver_quoting_test PRIVATE "${driver_src}/driver")
    target_link_libraries(wio_native_driver_quoting_test PRIVATE wio_native_driver)
    if(WIN32)
        target_link_libraries(wio_native_driver_quoting_test PRIVATE shell32)
    endif()
    add_test(NAME wio_native_driver_quoting COMMAND wio_native_driver_quoting_test)
    set_tests_properties(wio_native_driver_quoting PROPERTIES TIMEOUT 30 LABELS "driver;native;cli;correctness")
endif()

set(native_requirements_src "${driver_src}/codegen/wir_native_requirements.cpp")
add_library(wio_native_requirements STATIC "${native_requirements_src}")
target_link_libraries(wio_native_requirements PUBLIC wio_cpp_backend wio_bytecode_compiler wio_hash_support)

set(legacy_sources "${driver_src}/codegen/cpp_generator.cpp"
    "${driver_src}/codegen/detail/module_api_emitter.cpp")
file(GLOB legacy_includes CONFIGURE_DEPENDS "${driver_src}/codegen/detail/*.inl"
    "${driver_src}/codegen/detail/*.h")
add_library(wio_legacy_cpp_backend STATIC ${legacy_sources} ${legacy_includes})
target_link_libraries(wio_legacy_cpp_backend PUBLIC wio_frontend)
target_compile_definitions(wio_legacy_cpp_backend PRIVATE WIO_BUILD _CRT_SECURE_NO_WARNINGS)

foreach(driver_target IN ITEMS wio_native_driver wio_native_requirements wio_legacy_cpp_backend)
    target_include_directories(${driver_target} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(${driver_target} PUBLIC cxx_std_20)
    set_target_properties(${driver_target} PROPERTIES FOLDER "compiler/driver")
endforeach()
list(REMOVE_ITEM WIO_SOURCES ${WIO_DRIVER_SOURCES} "${native_requirements_src}" ${legacy_sources} ${legacy_includes})
