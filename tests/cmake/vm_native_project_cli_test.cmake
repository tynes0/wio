foreach(required WIO_EXECUTABLE WIO_VM_RUNNER WIO_ROOT WIO_OUTPUT_DIR)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
        message(FATAL_ERROR "VM project CLI test requires ${required}")
    endif()
endforeach()

get_filename_component(compiler_directory "${WIO_EXECUTABLE}" DIRECTORY)
get_filename_component(runner_directory "${WIO_VM_RUNNER}" DIRECTORY)
if(NOT compiler_directory STREQUAL runner_directory OR NOT EXISTS "${WIO_VM_RUNNER}")
    message(FATAL_ERROR "wio-vm must be built beside wio: ${WIO_VM_RUNNER} vs ${WIO_EXECUTABLE}")
endif()

set(project "${WIO_ROOT}/tests/projects/vm_native_cli")

function(run_checked label expected_result)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env "WIO_ROOT=${WIO_ROOT}" "${WIO_EXECUTABLE}" ${ARGN}
        WORKING_DIRECTORY "${project}"
        RESULT_VARIABLE result
        OUTPUT_VARIABLE output
        ERROR_VARIABLE error
    )
    if(NOT "${result}" STREQUAL "${expected_result}")
        message(FATAL_ERROR "${label} failed (${result}):\n${output}\n${error}")
    endif()
    set(command_output "${output}" PARENT_SCOPE)
    set(command_error "${error}" PARENT_SCOPE)
endfunction()

run_checked("VM native project build" 0 project build --backend vm --build-dir "${WIO_OUTPUT_DIR}" --rebuild)
run_checked("VM native project run" 0 project run --backend vm --build-dir "${WIO_OUTPUT_DIR}"
    --no-build -- "two words" "--literal")
if(NOT command_output MATCHES "vm-native:42")
    message(FATAL_ERROR "Native async bridge did not execute: ${command_output}\n${command_error}")
endif()

run_checked("VM incremental run" 0 project run --backend vm --build-dir "${WIO_OUTPUT_DIR}"
    -- "two words" "--literal")
if(NOT command_output MATCHES "vm-native:42" OR command_output MATCHES "(Generated|Reused|Native adapter cache)")
    message(FATAL_ERROR "VM payload/progress streams were mixed: ${command_output}\n${command_error}")
endif()

# Custom-native projects intentionally revalidate native dependencies and produce
# current bytecode. Their cache contract does not promise a whole-compiler skip. Inspect
# actual work instead of the obsolete "up to date" message (also absent in 0.20.28).
file(GLOB dependency_reports "${WIO_OUTPUT_DIR}/interop/vm_native_cli.vm-native.*.dependencies.json")
list(LENGTH dependency_reports dependency_count)
if(NOT dependency_count EQUAL 1)
    message(FATAL_ERROR "Expected one native dependency report: ${dependency_reports}")
endif()
list(GET dependency_reports 0 dependency_report)
file(READ "${dependency_report}" dependency_json)
string(JSON source_work GET "${dependency_json}" buildWork cppGenerationInvocations)
string(JSON cache_status GET "${dependency_json}" cacheStatus)
if(NOT source_work EQUAL 0)
    message(FATAL_ERROR "Unchanged native adapter C++ was regenerated: ${dependency_report}")
endif()
if(cache_status STREQUAL "hit")
    foreach(counter objectCompilationInvocations linkInvocations compileLinkInvocations)
        string(JSON work GET "${dependency_json}" buildWork "${counter}")
        if(NOT work EQUAL 0)
            message(FATAL_ERROR "Native cache hit unexpectedly performed ${counter}: ${work}")
        endif()
    endforeach()
elseif(cache_status STREQUAL "bypass")
    string(JSON reasons GET "${dependency_json}" incompleteReasons)
    if(NOT (APPLE AND reasons MATCHES "apple-toolchain-cache-reuse-pending") AND
       NOT reasons MATCHES "tool-loader-environment-unclassified")
        message(FATAL_ERROR "Unexpected cache bypass for the warm fixture: ${reasons}")
    endif()
    message(STATUS "Warm native artifact reuse not qualified: documented safe bypass (${reasons})")
else()
    message(FATAL_ERROR "Unexpected warm native cache result: ${cache_status}")
endif()

run_checked("Unknown backend rejection" 2 project run --backend invalid --build-dir "${WIO_OUTPUT_DIR}" --no-build)
run_checked("Legacy VM rejection" 2 project build --backend vm --cpp-backend legacy --build-dir "${WIO_OUTPUT_DIR}")

set(bytecode "${WIO_OUTPUT_DIR}/interop/vm_native_cli.wiob")
file(GLOB bridge "${WIO_OUTPUT_DIR}/interop/vm_native_cli.vm-native.dll"
    "${WIO_OUTPUT_DIR}/interop/vm_native_cli.vm-native.so"
    "${WIO_OUTPUT_DIR}/interop/vm_native_cli.vm-native.dylib")
list(LENGTH bridge bridge_count)
if(NOT bridge_count EQUAL 1)
    message(FATAL_ERROR "Expected exactly one VM native bridge: ${bridge}")
endif()
set(unicode_dir "${WIO_OUTPUT_DIR}/Unicode-ö-λ")
file(MAKE_DIRECTORY "${unicode_dir}")
file(COPY "${bytecode}" "${bridge}" DESTINATION "${unicode_dir}")
get_filename_component(bridge_name "${bridge}" NAME)
run_checked("UTF-8 module and native library paths" 0 --vm-run-bytecode "${unicode_dir}/vm_native_cli.wiob"
    --native-library "${unicode_dir}/${bridge_name}" -- "manifest-arg" "two words" "--literal")
run_checked("Missing dynamic registry rejection" 1 --vm-run-bytecode "${bytecode}"
    --native-library "${WIO_OUTPUT_DIR}/missing-registry")
if(NOT command_error MATCHES "does not exist")
    message(FATAL_ERROR "Missing registry diagnostic was lost: ${command_output}\n${command_error}")
endif()
file(WRITE "${WIO_OUTPUT_DIR}/invalid.wiob" "not bytecode")
run_checked("Malformed bytecode rejection" 1 --vm-run-bytecode "${WIO_OUTPUT_DIR}/invalid.wiob")
if(NOT command_error MATCHES "bytecode decode failed")
    message(FATAL_ERROR "Malformed module diagnostic was lost: ${command_output}\n${command_error}")
endif()

file(SHA256 "${bytecode}" previous_bytecode)
file(SHA256 "${bridge}" previous_bridge)
run_checked("Failed native build preserves bytecode" 1 "${project}/wio/main.wio"
    --target shared --output "${bridge}" --bytecode-sidecar "${bytecode}"
    --include-dir "${project}/native/include" --backend-arg "-fno-wio-test-forced-failure")
file(SHA256 "${bytecode}" current_bytecode)
file(SHA256 "${bridge}" current_bridge)
if(NOT previous_bytecode STREQUAL current_bytecode OR NOT previous_bridge STREQUAL current_bridge)
    message(FATAL_ERROR "A failed native build replaced a previously runnable VM artifact")
endif()
