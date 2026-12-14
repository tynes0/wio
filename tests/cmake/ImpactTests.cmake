if(Python3_Interpreter_FOUND AND NOT Python3_VERSION VERSION_LESS 3.9 AND NOT CMAKE_VERSION VERSION_LESS 3.21)
    add_test(NAME wio_std_import_spelling
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_std_import_spelling.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/std-import-spelling")
    wio_test_labels(wio_std_import_spelling std language parser semantic module freeze release-gate)
    set_tests_properties(wio_std_import_spelling PROPERTIES TIMEOUT 180)

    add_test(NAME wio_std_names_migration
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_std_names_migration.py")
    wio_test_labels(wio_std_names_migration std tools migration)
    set_tests_properties(wio_std_names_migration PROPERTIES TIMEOUT 60)

    add_test(NAME wio_std_style
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_std_style.py")
    wio_test_labels(wio_std_style std style tools)
    set_tests_properties(wio_std_style PROPERTIES TIMEOUT 60)

    add_test(NAME wio_bracket_sources
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_bracket_sources.py")
    wio_test_labels(wio_bracket_sources std migration tools)
    add_test(NAME wio_bracket_templates
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_bracket_sources.py"
            --wio "$<TARGET_FILE:wio_app>" --scratch "${CMAKE_BINARY_DIR}/bracket-templates")
    wio_test_labels(wio_bracket_templates cli migration interop)
    set_tests_properties(wio_bracket_sources wio_bracket_templates PROPERTIES TIMEOUT 120)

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
