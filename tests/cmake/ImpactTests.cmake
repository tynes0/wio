if(Python3_Interpreter_FOUND AND NOT Python3_VERSION VERSION_LESS 3.9 AND NOT CMAKE_VERSION VERSION_LESS 3.21)
    add_test(NAME wio_test_impact_selection
        COMMAND "${Python3_EXECUTABLE}" -m unittest discover
            -s "${CMAKE_SOURCE_DIR}/tests/tools" -p "test_impact_selection.py" -v)
    wio_test_labels(wio_test_impact_selection test-selection build provenance)
    set_tests_properties(wio_test_impact_selection PROPERTIES TIMEOUT 60)

    add_test(NAME wio_reference_inventory
        COMMAND "${Python3_EXECUTABLE}" -m unittest discover
            -s "${CMAKE_SOURCE_DIR}/tests/tools" -p "test_std_reference.py" -v)
    wio_test_labels(wio_reference_inventory reference documentation)
    set_tests_properties(wio_reference_inventory PROPERTIES TIMEOUT 60)

    add_test(NAME wio_reference_links
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tools/docs/check_reference.py")
    wio_test_labels(wio_reference_links reference documentation)
    set_tests_properties(wio_reference_links PROPERTIES TIMEOUT 60)
endif()
