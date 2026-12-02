include_guard(GLOBAL)

if(Python3_Interpreter_FOUND AND NOT Python3_VERSION VERSION_LESS 3.11)
    add_test(NAME wio_test_workspace_cleanup
        COMMAND "${Python3_EXECUTABLE}" -m unittest discover
            -s "${CMAKE_SOURCE_DIR}/tests/tools" -p "test_*workspace*.py" -v)
    wio_test_labels(wio_test_workspace_cleanup tooling cleanup workspace correctness)
    set_tests_properties(wio_test_workspace_cleanup PROPERTIES TIMEOUT 60)
endif()
