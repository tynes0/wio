include_guard(GLOBAL)

if(Python3_Interpreter_FOUND AND TARGET wio_version)
    add_test(NAME wio_test_version_tool_build
        COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}" --config $<CONFIG>
            --target wio_version --parallel 2)
    set_tests_properties(wio_test_version_tool_build PROPERTIES
        FIXTURES_SETUP wio_version_binary TIMEOUT 600)
    wio_test_labels(wio_test_version_tool_build tooling version release build)

    add_test(NAME wio_test_version_tool
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_version_tool.py"
            --tool "${WIO_VERSION_EXECUTABLE}" --scratch "${CMAKE_BINARY_DIR}/version-tool-tests")
    set_tests_properties(wio_test_version_tool PROPERTIES
        FIXTURES_REQUIRED wio_version_binary TIMEOUT 120)
    wio_test_labels(wio_test_version_tool tooling version release correctness)
endif()
