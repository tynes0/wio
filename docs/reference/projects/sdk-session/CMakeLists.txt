cmake_minimum_required(VERSION 3.20)
project(WioSdkSessionExample LANGUAGES CXX)

find_package(WioVmRuntime CONFIG REQUIRED)
if(NOT DEFINED WIO_BYTECODE)
    message(FATAL_ERROR "Pass -DWIO_BYTECODE=/absolute/path/to/session.wiob")
endif()

wio_add_vm_module(session_shared BYTECODE "${WIO_BYTECODE}")
wio_add_vm_module(session_static STATIC BYTECODE "${WIO_BYTECODE}" GETTER ExampleSession)

add_executable(session_host host/main.cpp)
target_compile_features(session_host PRIVATE cxx_std_20)
target_link_libraries(session_host PRIVATE session_static Wio::wio_sdk ${CMAKE_DL_LIBS} Threads::Threads)
if(MSVC AND WioVmRuntime_MSVC_STATIC_RUNTIME)
    set_property(TARGET session_host PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

enable_testing()
add_test(NAME sdk_session_example COMMAND session_host "$<TARGET_FILE:session_shared>")
set_tests_properties(sdk_session_example PROPERTIES TIMEOUT 30)
