# Cli test registrations. Included in the app directory scope.

find_package(Python3 COMPONENTS Interpreter QUIET)
add_wio_output_test(wio_cpp_forward_container_layout
    "${CMAKE_SOURCE_DIR}/tests/wir_cpp_forward_container_layout_run.wio" "forward-layout:168" --run)
wio_test_labels(wio_cpp_forward_container_layout native codegen layout containers regression)
include("${CMAKE_SOURCE_DIR}/tests/cmake/ImpactTests.cmake")
include("${CMAKE_SOURCE_DIR}/tests/cmake/VersionToolTests.cmake")
include("${CMAKE_SOURCE_DIR}/tests/cmake/WorkspaceCleanupTests.cmake")
if(Python3_Interpreter_FOUND)
    add_test(NAME wio_result_force_failure_parity
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_SOURCE_DIR}/tests/cli/result_force_failure.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --output "${CMAKE_BINARY_DIR}/result-force-failure")
    wio_test_labels(wio_result_force_failure_parity std result native vm differential panic release-gate)
    set_tests_properties(wio_result_force_failure_parity PROPERTIES TIMEOUT 420)

    add_test(NAME wio_makewio_manifest_parser
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/manifest_parser.py"
            --wio "$<TARGET_FILE:wio_app>" --runner "$<TARGET_FILE:wio_vm_runner>"
            --root "${CMAKE_SOURCE_DIR}" --scratch "${CMAKE_BINARY_DIR}/makewio-parser")
    wio_test_labels(wio_makewio_manifest_parser cli manifest packages vm frontend)
    set_tests_properties(wio_makewio_manifest_parser PROPERTIES TIMEOUT 300)
    add_test(NAME wio_makewio_manifest_native_final
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/manifest_parser.py"
            --wio "$<TARGET_FILE:wio_app>" --runner "$<TARGET_FILE:wio_vm_runner>"
            --root "${CMAKE_SOURCE_DIR}" --scratch "${CMAKE_BINARY_DIR}/makewio-native"
            --backend native ManifestParser.test_wio_parser_contract)
    wio_test_labels(wio_makewio_manifest_native_final cli manifest packages native parity)
    set_tests_properties(wio_makewio_manifest_native_final PROPERTIES TIMEOUT 300)

    add_test(NAME wio_source_package_install
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_source_package_install.py"
            --build "${CMAKE_BINARY_DIR}" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-install" --cmake "${CMAKE_COMMAND}")
    wio_test_labels(wio_source_package_install packages packaging reference cmake)
    set_tests_properties(wio_source_package_install PROPERTIES TIMEOUT 30)

    add_test(NAME wio_source_package_cli
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/source_packages.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-cli")
    wio_test_labels(wio_source_package_cli cli frontend packages imports vm cache)
    set_tests_properties(wio_source_package_cli PROPERTIES TIMEOUT 300)
    add_test(NAME wio_source_package_graph_cli
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/source_package_graph.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-graph")
    wio_test_labels(wio_source_package_graph_cli cli frontend packages imports vm graph)
    set_tests_properties(wio_source_package_graph_cli PROPERTIES TIMEOUT 360)
    add_test(NAME wio_source_package_native_inputs_cli
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/source_package_native.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-native-inputs")
    wio_test_labels(wio_source_package_native_inputs_cli cli packages native vm graph cache manifest)
    set_tests_properties(wio_source_package_native_inputs_cli PROPERTIES TIMEOUT 900)
    add_test(NAME wio_source_package_native_inputs_final
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/source_package_native.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-native-inputs-final" --backend native
            NativePackages.test_one_native_producer_for_the_diamond
            NativePackages.test_preserved_mtime_header_edit_invalidates_native_code
            NativePackages.test_preserved_mtime_native_source_edit_invalidates_native_code
            NativePackages.test_failed_native_compile_preserves_previous_program
            NativePackages.test_prebuilt_archives_use_dependency_link_order_and_content_hashes
            NativePackages.test_native_static_sdk_host_keeps_package_native_inputs)
    wio_test_labels(wio_source_package_native_inputs_final cli packages native parity cache)
    set_tests_properties(wio_source_package_native_inputs_final PROPERTIES TIMEOUT 900)
    add_test(NAME wio_source_package_graph_native_final
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/source_package_graph.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-graph-native" --backend native
            PackageGraph.test_diamond_has_one_instance_and_explicit_edges
            PackageGraph.test_project_package_has_the_same_graph_and_visibility
            PackageGraph.test_transitive_edit_with_preserved_mtime_invalidates_warm_output
            PackageGraph.test_bad_graph_preserves_previous_working_outputs)
    wio_test_labels(wio_source_package_graph_native_final cli frontend packages imports native parity graph cache)
    set_tests_properties(wio_source_package_graph_native_final PROPERTIES TIMEOUT 360)
    add_test(NAME wio_source_package_native_final
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/source_packages.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/source-package-native" --backend native
            SourcePackages.test_project_run_and_warm_edit
            SourcePackages.test_explicit_exported_submodule_and_alias_run
            SourcePackages.test_realm_less_module_aliases_share_one_declaration_and_initialization)
    wio_test_labels(wio_source_package_native_final cli frontend packages imports native parity cache)
    set_tests_properties(wio_source_package_native_final PROPERTIES TIMEOUT 300)
    add_test(NAME wio_source_package_reference
        COMMAND "$<TARGET_FILE:wio_app>" project run
            --project "${CMAKE_SOURCE_DIR}/docs/reference/projects/source-packages/app"
            --build-dir "${CMAKE_BINARY_DIR}/source-package-reference" --backend vm)
    wio_test_labels(wio_source_package_reference packages reference cli vm)
    set_tests_properties(wio_source_package_reference PROPERTIES
        TIMEOUT 120 PASS_REGULAR_EXPRESSION "package-reference:42"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}")
endif()

if(Python3_Interpreter_FOUND)
    add_test(NAME wio_cli_daily_contracts
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/daily_contracts.py"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/daily-cli-contracts"
            --cmake "${CMAKE_COMMAND}" --generator "${CMAKE_GENERATOR}"
            --make-program "${CMAKE_MAKE_PROGRAM}")
    wio_test_labels(wio_cli_daily_contracts cli project discovery output cmake)
    set_tests_properties(wio_cli_daily_contracts PROPERTIES TIMEOUT 480)

    add_executable(wio_build_lifecycle_driver
        "${CMAKE_SOURCE_DIR}/tests/build_lifecycle_driver.cpp"
        "${CMAKE_SOURCE_DIR}/runtime/src/std_fs.cpp")
    target_link_libraries(wio_build_lifecycle_driver PRIVATE wio_runtime_host wio_hash_support)
    set_target_properties(wio_build_lifecycle_driver PROPERTIES FOLDER "tests/cli")
    add_test(NAME wio_build_lifecycle
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/build_lifecycle.py"
            --driver "$<TARGET_FILE:wio_build_lifecycle_driver>"
            --wio "$<TARGET_FILE:wio_app>" --root "${CMAKE_SOURCE_DIR}")
    wio_test_labels(wio_build_lifecycle cli build process packaging filesystem cancellation)
    set_tests_properties(wio_build_lifecycle PROPERTIES TIMEOUT 60)
endif()
if(Python3_Interpreter_FOUND)
    foreach(parity_fixture IN ITEMS
        component_values application_delta movement hash numeric_fit owned_resources owned_globals
        array_get tuple_make tuple_cleanup tuple_short_pack tuple_short_repro nullable_flow nullable_fields
        nullable_compound_repro nullable_field_repro object_return_chain field_receiver_lifetime borrowed_capture
        callable_cleanup bound_methods bound_method_repro task_members task_member_repro
        recoverable_cancellation recoverable_cancellation_repro
        array_patterns array_pattern_repro array_pattern_cleanup
        attribute_pipeline_repro attribute_around_pipeline attribute_around_result attribute_around_skip
        attribute_behavioral_pipeline attribute_behavioral_ordering attribute_behavioral_async_result
        attribute_typed_receiver_pre behavior_lifecycle behavior_async_suspend behavior_failure behavior_async_failure
        behavior_skip_cleanup behavior_async_cancel behavior_post_failure behavior_pre_failure)
        add_test(NAME wio_vm_parity_${parity_fixture}
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/backend_parity.py"
                --wio "$<TARGET_FILE:wio_app>" --runner "$<TARGET_FILE:wio_vm_runner>"
                --root "${CMAKE_SOURCE_DIR}" --scratch "${CMAKE_BINARY_DIR}/parity"
                --fixture "${parity_fixture}")
        wio_test_labels(wio_vm_parity_${parity_fixture} cli vm native parity correctness)
        set_tests_properties(wio_vm_parity_${parity_fixture} PROPERTIES TIMEOUT 480)
    endforeach()
    set(WIO_LIBRARY_TEST_MINGW "")
    if(MINGW)
        set(WIO_LIBRARY_TEST_MINGW "true")
    endif()
    add_test(NAME wio_vm_library_bytecode_first
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_library_bytecode_first.py"
            --wio "$<TARGET_FILE:wio_app>" --wio-root "${CMAKE_SOURCE_DIR}"
            --build "${CMAKE_BINARY_DIR}" --scratch "${CMAKE_BINARY_DIR}/vm-lib-first"
            --cxx "${CMAKE_CXX_COMPILER}" --generator "${CMAKE_GENERATOR}"
            --platform "${CMAKE_GENERATOR_PLATFORM}" --config "$<CONFIG>" --mingw "${WIO_LIBRARY_TEST_MINGW}")
    wio_test_labels(wio_vm_library_bytecode_first cli project vm shared static bytecode build)
    set_tests_properties(wio_vm_library_bytecode_first PROPERTIES TIMEOUT 600)
      add_test(NAME wio_vm_library_native_cache
          COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_library_native_cache.py"
              --wio "$<TARGET_FILE:wio_app>" --wio-root "${CMAKE_SOURCE_DIR}"
              --build "${CMAKE_BINARY_DIR}" --scratch "${CMAKE_BINARY_DIR}/vm-lib-cache"
              --cxx "${CMAKE_CXX_COMPILER}" --generator "${CMAKE_GENERATOR}"
              --platform "${CMAKE_GENERATOR_PLATFORM}" --config "$<CONFIG>" --mingw "${WIO_LIBRARY_TEST_MINGW}")
      wio_test_labels(wio_vm_library_native_cache cli project vm shared static native cache cohort build)
      set_tests_properties(wio_vm_library_native_cache PROPERTIES TIMEOUT 600)
      add_test(NAME wio_vm_project_frozen_inputs
          COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_project_frozen_inputs.py"
              --source "${CMAKE_SOURCE_DIR}")
      wio_test_labels(wio_vm_project_frozen_inputs cli project vm native cache cohort security)
      set_tests_properties(wio_vm_project_frozen_inputs PROPERTIES TIMEOUT 90)
    add_test(NAME wio_vm_native_adapter_cache
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_native_adapter_cache.py"
            --wio "$<TARGET_FILE:wio_app>" --runner "$<TARGET_FILE:wio_vm_runner>"
            --wio-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/vm-native-adapter-cache-tests")
    wio_test_labels(wio_vm_native_adapter_cache cli project vm native cache cohort build)
    set_tests_properties(wio_vm_native_adapter_cache PROPERTIES TIMEOUT 600)
    add_test(NAME wio_vm_native_dependencies
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_native_dependencies.py"
            --wio "$<TARGET_FILE:wio_app>" --wio-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/vm-native-dependencies-tests")
    wio_test_labels(wio_vm_native_dependencies cli project vm native dependency build)
    set_tests_properties(wio_vm_native_dependencies PROPERTIES TIMEOUT 300)
    add_test(NAME wio_vm_native_requirements
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_native_requirements.py"
            --wio "$<TARGET_FILE:wio_app>" --wio-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/vm-native-requirements-tests")
    wio_test_labels(wio_vm_native_requirements cli project vm native identity build)
    set_tests_properties(wio_vm_native_requirements PROPERTIES TIMEOUT 300)
    add_test(NAME wio_vm_bytecode_first
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_bytecode_first.py"
            --wio "$<TARGET_FILE:wio_app>" --wio-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/vm-bytecode-first-tests")
    wio_test_labels(wio_vm_bytecode_first cli project vm bytecode native build)
    set_tests_properties(wio_vm_bytecode_first PROPERTIES TIMEOUT 300)
    add_test(NAME wio_vm_execution_budget
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/vm_execution_budget.py"
            --wio "$<TARGET_FILE:wio_app>" --runner "$<TARGET_FILE:wio_vm_runner>"
            --wio-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/vm-execution-budget-tests")
    wio_test_labels(wio_vm_execution_budget cli project vm policy artifact)
    set_tests_properties(wio_vm_execution_budget PROPERTIES TIMEOUT 300)
    add_test(NAME wio_project_analysis_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/project_check.py"
            --wio "$<TARGET_FILE:wio_app>"
            --wio-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/project-analysis-check-tests")
    wio_test_labels(wio_project_analysis_check cli project analysis)
    set_tests_properties(wio_project_analysis_check PROPERTIES TIMEOUT 180)
    add_test(NAME wio_cli_pipeline_boundaries
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/cli/pipeline_boundaries.py"
            --wio "$<TARGET_FILE:wio_app>" --source-root "${CMAKE_SOURCE_DIR}"
            --scratch "${CMAKE_BINARY_DIR}/pipeline-boundary-tests")
    wio_test_labels(wio_cli_pipeline_boundaries cli pipeline stage-boundary native bytecode)
    set_tests_properties(wio_cli_pipeline_boundaries PROPERTIES TIMEOUT 300)
endif()

add_test(NAME wio_playground_launcher_options
    COMMAND ${CMAKE_COMMAND} "-DWIO_LAUNCHER=$<TARGET_FILE:wio_playground>"
        "-DWIO_CONFIG=$<CONFIG>" "-DWIO_MULTI_CONFIG=${WIO_PLAYGROUND_MULTI_CONFIG}"
        -P "${CMAKE_SOURCE_DIR}/tests/cmake/playground_launcher_options_test.cmake")
wio_test_labels(wio_playground_launcher_options cli playground)
foreach(mode IN ITEMS profiles signature)
    add_test(NAME wio_playground_launcher_${mode}
        COMMAND ${CMAKE_COMMAND} "-DWIO_LAUNCHER=$<TARGET_FILE:wio_playground>"
            "-DWIO_EXECUTABLE=$<TARGET_FILE:wio_app>" "-DWIO_ROOT=${CMAKE_SOURCE_DIR}"
            "-DWIO_CONFIG=$<CONFIG>" "-DWIO_BUILD_DIR=${CMAKE_BINARY_DIR}"
            "-DWIO_MULTI_CONFIG=${WIO_PLAYGROUND_MULTI_CONFIG}"
            "-DWIO_EXE_SUFFIX=${CMAKE_EXECUTABLE_SUFFIX}" "-DWIO_TEST_MODE=${mode}"
            "-DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/playground-launcher-${mode}"
            -P "${CMAKE_SOURCE_DIR}/tests/cmake/playground_launcher_project_test.cmake")
    wio_test_labels(wio_playground_launcher_${mode} cli playground native vm)
    set_tests_properties(wio_playground_launcher_${mode} PROPERTIES TIMEOUT 720 RUN_SERIAL TRUE)
endforeach()

add_test(
    NAME wio_cmake_test_catalog
    COMMAND ${CMAKE_COMMAND}
        "-DWIO_CTEST=${CMAKE_CTEST_COMMAND}"
        "-DWIO_BUILD_DIR=${CMAKE_BINARY_DIR}"
        "-DWIO_ROOT=${CMAKE_SOURCE_DIR}"
        "-DWIO_CONFIG=$<CONFIG>"
        -P "${CMAKE_SOURCE_DIR}/tests/cmake/test_catalog_test.cmake"
)
wio_test_labels(wio_cmake_test_catalog cli cmake)
set_tests_properties(wio_cmake_test_catalog PROPERTIES TIMEOUT 60)

add_test(
    NAME wio_vm_native_project_cli
    COMMAND ${CMAKE_COMMAND}
        "-DWIO_EXECUTABLE=$<TARGET_FILE:wio_app>"
        "-DWIO_VM_RUNNER=$<TARGET_FILE:wio_vm_runner>"
        "-DWIO_ROOT=${CMAKE_SOURCE_DIR}"
        "-DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/vm-native-project-cli-test"
        -P "${CMAKE_SOURCE_DIR}/tests/cmake/vm_native_project_cli_test.cmake"
)
wio_test_labels(wio_vm_native_project_cli cli)

set_tests_properties(
    wio_vm_native_project_cli
    PROPERTIES LABELS "vm;native;project;cli" TIMEOUT 180
)

add_test(
    NAME wio_wir_emit_cli
    COMMAND
        ${CMAKE_COMMAND}
        "-DWIO_EXECUTABLE=$<TARGET_FILE:wio_app>"
        "-DWIO_CLI_EXECUTABLE=${WIO_SELFHOST_CLI_OUTPUT}"
        "-DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/wir_emit_cli_input.wio"
        "-DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/wir-emit-cli-test"
        -P "${CMAKE_SOURCE_DIR}/tests/cmake/wir_emit_cli_test.cmake"
)
wio_test_labels(wio_wir_emit_cli cli)

set_tests_properties(
    wio_wir_emit_cli
    PROPERTIES LABELS "wir;cli"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_wir_cpp_backend_cli
    COMMAND
        ${CMAKE_COMMAND}
        "-DWIO_EXECUTABLE=$<TARGET_FILE:wio_app>"
        "-DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/wir_emit_cli_input.wio"
        "-DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/wir-cpp-backend-cli-test"
        -P "${CMAKE_SOURCE_DIR}/tests/cmake/wir_cpp_backend_cli_test.cmake"
)
wio_test_labels(wio_wir_cpp_backend_cli cli)

set_tests_properties(
    wio_wir_cpp_backend_cli
    PROPERTIES LABELS "wir;cpp-backend;cli"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_wir_cpp_project_differential
    COMMAND
        ${CMAKE_COMMAND}
        "-DWIO_EXECUTABLE=$<TARGET_FILE:wio_app>"
        "-DWIO_ROOT=${CMAKE_SOURCE_DIR}"
        "-DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/wir-cpp-project-differential"
        -P "${CMAKE_SOURCE_DIR}/tests/cmake/wir_cpp_project_differential_test.cmake"
)
wio_test_labels(wio_wir_cpp_project_differential cli)

set_tests_properties(
    wio_wir_cpp_project_differential
    PROPERTIES LABELS "wir;cpp-backend;project;std;native;differential;release-gate"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    TIMEOUT 300
    RESOURCE_LOCK wio_distribution_package
)

add_test(
    NAME wio_test_file_cli_check
    COMMAND $<TARGET_FILE:wio_app> file check "${CMAKE_SOURCE_DIR}/tests/test1.wio"
)
wio_test_labels(wio_test_file_cli_check cli)

set_tests_properties(
    wio_test_file_cli_check
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_file_cli_tokens
    COMMAND $<TARGET_FILE:wio_app> file tokens "${CMAKE_SOURCE_DIR}/tests/test1.wio"
)
wio_test_labels(wio_test_file_cli_tokens cli)

set_tests_properties(
    wio_test_file_cli_tokens
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_file_cli_run_args_forwarding
    COMMAND $<TARGET_FILE:wio_app> file run "${CMAKE_SOURCE_DIR}/tests/file_run_args_forwarding_run.wio" -- alpha "two words" "--literal" "amp&ersand" "--"
)
wio_test_labels(wio_test_file_cli_run_args_forwarding cli)

set_tests_properties(
    wio_test_file_cli_run_args_forwarding
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_file_cli_run_exit_code
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/file_run_exit_code.wio
        -DWIO_EXPECT_EXIT_CODE=37
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioExpectExitCode.cmake"
)
wio_test_labels(wio_test_file_cli_run_exit_code cli)

set_tests_properties(
    wio_test_file_cli_run_exit_code
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_file_cli_run_uses_hidden_output
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/file_run_args_forwarding_run.wio
        -DWIO_MODE=file-run
        -DWIO_WORK_DIR=${CMAKE_BINARY_DIR}/artifact-policy/file-cli-run
        -DWIO_EXPECT=file-run-args-ok
        "-DWIO_ARGS=--;alpha;two words;--literal;amp&ersand;--"
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioArtifactPolicy.cmake"
)
wio_test_labels(wio_test_file_cli_run_uses_hidden_output cli)

set_tests_properties(
    wio_test_file_cli_run_uses_hidden_output
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_env_cli_print
    COMMAND $<TARGET_FILE:wio_app> env print --wio-root "${CMAKE_SOURCE_DIR}" --shell powershell --add-path
)
wio_test_labels(wio_test_env_cli_print cli)

set_tests_properties(
    wio_test_env_cli_print
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_env_cli_setup_preview
    COMMAND $<TARGET_FILE:wio_app> env setup --wio-root "${CMAKE_SOURCE_DIR}" --no-prompt --add-path
)
wio_test_labels(wio_test_env_cli_setup_preview cli)

set_tests_properties(
    wio_test_env_cli_setup_preview
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_env_cli_status
    COMMAND $<TARGET_FILE:wio_app> env status --wio-root "${CMAKE_SOURCE_DIR}"
)
wio_test_labels(wio_test_env_cli_status cli)

set_tests_properties(
    wio_test_env_cli_status
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_env_cli_remove_preview
    COMMAND $<TARGET_FILE:wio_app> env remove --wio-root "${CMAKE_SOURCE_DIR}" --no-prompt --remove-path
)
wio_test_labels(wio_test_env_cli_remove_preview cli)

set_tests_properties(
    wio_test_env_cli_remove_preview
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_env_cli_doctor
    COMMAND $<TARGET_FILE:wio_app> env doctor --wio-root "${CMAKE_SOURCE_DIR}"
)
wio_test_labels(wio_test_env_cli_doctor cli)

set_tests_properties(
    wio_test_env_cli_doctor
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_env_cli_backend_smoke
    COMMAND $<TARGET_FILE:wio_app> env doctor --wio-root "${CMAKE_SOURCE_DIR}" --backend-smoke
)
wio_test_labels(wio_test_env_cli_backend_smoke cli)

set_tests_properties(
    wio_test_env_cli_backend_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        TIMEOUT 120
)

add_test(
    NAME wio_test_cli_help_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioCliHelpSmoke.cmake"
)
wio_test_labels(wio_test_cli_help_smoke cli)

set_tests_properties(
    wio_test_cli_help_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_attribute_migration_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SCRATCH_ROOT=${CMAKE_BINARY_DIR}/attribute-migration-smoke
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioAttributeMigrationSmoke.cmake"
)
wio_test_labels(wio_test_attribute_migration_smoke cli freeze)

set_tests_properties(
    wio_test_attribute_migration_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_self_hosted_cli_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/entry_default_void_run.wio
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioSelfHostedCliSmoke.cmake"
)
wio_test_labels(wio_test_self_hosted_cli_smoke cli)

add_test(
    NAME wio_test_self_hosted_dev_cli_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_BUILD_DIR=${CMAKE_BINARY_DIR}
        -DWIO_CONFIG=$<CONFIG>
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioSelfHostedDevCliSmoke.cmake"
)
wio_test_labels(wio_test_self_hosted_dev_cli_smoke cli)

set_tests_properties(
    wio_test_self_hosted_dev_cli_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        TIMEOUT 300
)

set_tests_properties(
    wio_test_self_hosted_cli_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_package_cli_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_BUILD_DIR=${CMAKE_BINARY_DIR}
        -DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/package-smoke
        -DWIO_CONFIG=$<CONFIG>
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioPackageSmoke.cmake"
)
wio_test_labels(wio_test_package_cli_smoke cli)

set_tests_properties(
    wio_test_package_cli_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        RESOURCE_LOCK wio_distribution_package
        RUN_SERIAL TRUE
)

add_test(
    NAME wio_test_perf_cli_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/perf-smoke-test
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioPerfSmoke.cmake"
)
wio_test_labels(wio_test_perf_cli_smoke cli)

set_tests_properties(
    wio_test_perf_cli_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
        RESOURCE_LOCK wio_distribution_package
)

add_test(
    NAME wio_test_project_cli_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/project-smoke
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioProjectSmoke.cmake"
)
wio_test_labels(wio_test_project_cli_smoke cli)

set_tests_properties(
    wio_test_project_cli_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_project_emit_cpp_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/project-emit-cpp-smoke
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioProjectEmitCppSmoke.cmake"
)
wio_test_labels(wio_test_project_emit_cpp_smoke cli)

set_tests_properties(
    wio_test_project_emit_cpp_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_project_test_package_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/project-test-package-smoke
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioProjectTestPackageSmoke.cmake"
)
wio_test_labels(wio_test_project_test_package_smoke cli)

set_tests_properties(
    wio_test_project_test_package_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_hybrid_project_cli_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/hybrid-project-smoke
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioHybridProjectSmoke.cmake"
)
wio_test_labels(wio_test_hybrid_project_cli_smoke cli)

set_tests_properties(
    wio_test_hybrid_project_cli_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_example_binding_import
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DEXAMPLE_ROOT=${CMAKE_SOURCE_DIR}/examples/binding_import
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/binding-example-smoke
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioBindingExample.cmake"
)
wio_test_labels(wio_test_example_binding_import cli)

set_tests_properties(
    wio_test_example_binding_import
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_packaged_file_run_uses_user_cache
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_BUILD_DIR=${CMAKE_BINARY_DIR}
        -DWIO_OUTPUT_DIR=${CMAKE_BINARY_DIR}/package-file-run-smoke
        -DWIO_CONFIG=$<CONFIG>
        -DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/file_run_args_forwarding_run.wio
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioPackagedFileRunSmoke.cmake"
)
wio_test_labels(wio_test_packaged_file_run_uses_user_cache cli)

set(WIO_QUALIFICATION_BACKEND_ROOT "")

get_filename_component(wio_qualification_compiler_name "${CMAKE_CXX_COMPILER}" NAME)

if(WIN32 AND wio_qualification_compiler_name MATCHES "^g\\+\\+(\\.exe)?$")
    get_filename_component(wio_qualification_compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
    get_filename_component(WIO_QUALIFICATION_BACKEND_ROOT "${wio_qualification_compiler_bin}" DIRECTORY)
endif()

if(WIN32 AND Python3_Interpreter_FOUND)
    add_test(NAME wio_installer_staging
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/tests/tools/test_installer_staging.py" -v)
    wio_test_labels(wio_installer_staging cli packaging lifecycle windows)
    set_tests_properties(wio_installer_staging PROPERTIES TIMEOUT 90)
endif()

add_test(
    NAME wio_test_installed_package_qualification
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_BUILD_DIR=${CMAKE_BINARY_DIR}
        -DWIO_SCRATCH_DIR=${CMAKE_SOURCE_DIR}/.wio-qualification
        -DWIO_CONFIG=$<CONFIG>
        -DWIO_PORTABLE_BACKEND_ROOT=${WIO_QUALIFICATION_BACKEND_ROOT}
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioInstalledPackageQualification.cmake"
)
wio_test_labels(wio_test_installed_package_qualification cli)

set_tests_properties(
    wio_test_installed_package_qualification
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        TIMEOUT 900
        RESOURCE_LOCK wio_distribution_package
        RUN_SERIAL TRUE
)

set_tests_properties(
    wio_test_packaged_file_run_uses_user_cache
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        RESOURCE_LOCK wio_distribution_package
        RUN_SERIAL TRUE
)

add_test(
    NAME wio_test_binding_import_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_OUTPUT=${CMAKE_BINARY_DIR}/generated/binding_import_smoke.wio
        "-DWIO_TOOL_ARGS=bind;import;--header;${CMAKE_SOURCE_DIR}/tests/native/binding_import_smoke.h;--realm;binding_import_smoke;--output;${CMAKE_BINARY_DIR}/generated/binding_import_smoke.wio"
        "-DWIO_COMPILER_ARGS=--dry-run;--target;static;--include-dir;${CMAKE_SOURCE_DIR}/tests/native"
        "-DWIO_EXPECT_1=const DefaultPort: i32 = 8080;"
        "-DWIO_EXPECT_2=component color3 with native, cpp::name(binding_import_smoke::color3) {"
        "-DWIO_EXPECT_3=rgb: [u8; 3];"
        "-DWIO_EXPECT_4=flagset feature_mask with native, abi::type(u32), cpp::name(binding_import_smoke::feature_mask) {"
        "-DWIO_EXPECT_5=using cpp::header(\"binding_import_smoke.h\");"
        "-DWIO_EXPECT_6=with native, cpp::name(binding_import_smoke::Scale)"
        -P "${CMAKE_SOURCE_DIR}/cmake/RunBindingGenerationSmoke.cmake"
)
wio_test_labels(wio_test_binding_import_smoke cli traceability)

set_tests_properties(
    wio_test_binding_import_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_binding_manifest_smoke
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_OUTPUT=${CMAKE_BINARY_DIR}/generated/binding_manifest_smoke.wio
        "-DWIO_TOOL_ARGS=bind;new;--manifest;${CMAKE_SOURCE_DIR}/tests/native/binding_manifest_smoke.json;--output;${CMAKE_BINARY_DIR}/generated/binding_manifest_smoke.wio"
        "-DWIO_COMPILER_ARGS=--dry-run;--target;static;--include-dir;${CMAKE_SOURCE_DIR}/tests/native"
        "-DWIO_EXPECT_1=const DefaultPort: i32 = 8080;"
        "-DWIO_EXPECT_2=component color3 with native, cpp::name(binding_import_smoke::color3) {"
        "-DWIO_EXPECT_3=flagset feature_mask with abi::type(u32) {"
        "-DWIO_EXPECT_4=fn Scale(value: ref color3, factor: f32) with native, cpp::name(binding_import_smoke::Scale);"
        "-DWIO_EXPECT_5=using cpp::header(\"binding_import_smoke.h\");"
        "-DWIO_EXPECT_6=with native, cpp::name(binding_import_smoke::Scale)"
        -P "${CMAKE_SOURCE_DIR}/cmake/RunBindingGenerationSmoke.cmake"
)
wio_test_labels(wio_test_binding_manifest_smoke cli traceability)

set_tests_properties(
    wio_test_binding_manifest_smoke
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_test(
    NAME wio_test_cli_path_dispatch_console_output
    COMMAND
        ${CMAKE_COMMAND}
        -DWIO_EXE=$<TARGET_FILE:wio_app>
        -DWIO_SOURCE=${CMAKE_SOURCE_DIR}/tests/entry_default_void_run.wio
        -DWIO_SCRATCH_DIR=${CMAKE_BINARY_DIR}/cli_path_dispatch_console_output
        -P "${CMAKE_SOURCE_DIR}/cmake/RunWioCliPathDispatchConsoleSmoke.cmake"
)
wio_test_labels(wio_test_cli_path_dispatch_console_output cli)

set_tests_properties(
    wio_test_cli_path_dispatch_console_output
    PROPERTIES WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)

add_wio_output_test(
    wio_test_cli_migrate_application_rewrite_run
    "${CMAKE_SOURCE_DIR}/tests/cli_migrate_application_rewrite_run.wio"
    "cli-migrate-application-rewrite-ok"
    --run --module-dir "${CMAKE_SOURCE_DIR}/cli" --module-dir "${CMAKE_SOURCE_DIR}/cli/vendor"
)
wio_test_labels(wio_test_cli_migrate_application_rewrite_run cli freeze)

set_tests_properties(
    wio_test_cli_migrate_application_rewrite_run
    PROPERTIES ENVIRONMENT "WIO_ROOT=${CMAKE_SOURCE_DIR}"
)
