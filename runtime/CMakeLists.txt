set(WIO_RUNTIME_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

# Pure hashing support for compiler-side identities without linking OS/runtime services.
add_library(wio_hash_support STATIC "${CMAKE_CURRENT_SOURCE_DIR}/src/std_hash.cpp")
target_include_directories(wio_hash_support PUBLIC "${WIO_RUNTIME_INCLUDE_DIR}")
set_target_properties(wio_hash_support PROPERTIES FOLDER "compiler" POSITION_INDEPENDENT_CODE ON)

if(BUILD_TESTING)
    add_executable(wio_sha256_stream_test "${CMAKE_SOURCE_DIR}/tests/sha256_stream_test.cpp")
    target_link_libraries(wio_sha256_stream_test PRIVATE wio_hash_support)
    set_target_properties(wio_sha256_stream_test PROPERTIES FOLDER "tests/runtime")
    add_test(NAME wio_sha256_stream COMMAND wio_sha256_stream_test)
    set_tests_properties(wio_sha256_stream PROPERTIES LABELS "runtime;hash;memory;build" TIMEOUT 30)
    add_executable(wio_sha256_workspace_test "${CMAKE_SOURCE_DIR}/tests/sha256_workspace_test.cpp")
    target_link_libraries(wio_sha256_workspace_test PRIVATE wio_hash_support)
    set_target_properties(wio_sha256_workspace_test PROPERTIES FOLDER "tests/runtime")
    add_test(NAME wio_sha256_workspace COMMAND wio_sha256_workspace_test)
    set_tests_properties(wio_sha256_workspace PROPERTIES LABELS "runtime;hash;memory;build" TIMEOUT 30)
endif()

set(WIO_RUNTIME_HEADERS
    "${WIO_RUNTIME_INCLUDE_DIR}/wio_build_paths.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/wio_package_transaction.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/detail/owned_process.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/wir_module_globals.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/detail/sha256_state.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_benchmark.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/benchmark_memory.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/wio_benchmark_allocations.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/float_parse.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/wir_task_abi.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/wir_inline_place.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/integer_format.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/stream_format.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/formatted_size.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/floating_format.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/value_format.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/constant_value.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/entry_args.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/format.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/fit.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/intrinsics.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/ref.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/io_errors.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_assert.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_builders.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_async.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_async_fs.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_async_net.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_async_process.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_bigint.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_console.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_concurrency.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_convert.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_encoding.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_fs.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_hash.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_math.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_net.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_io.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_process.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_random.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_regex.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_serialization.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_text.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/text.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_time.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_utility.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_type_traits.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/std_unicode.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/type_reflection.h"
    "${WIO_RUNTIME_INCLUDE_DIR}/utf8proc.h"
)

set(WIO_RUNTIME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/entry_args.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_assert.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_console.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_convert.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_fs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_hash.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_math.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_net.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_io.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_process.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_random.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_regex.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_time.cpp"
)

set(WIO_BACKEND_RUNTIME_DIR "${CMAKE_BINARY_DIR}/runtime/backend")
set(WIO_BACKEND_RUNTIME_LIB "${WIO_BACKEND_RUNTIME_DIR}/libwio_runtime.a")
set(WIO_BACKEND_RUNTIME_OBJ_ENTRY_ARGS "${WIO_BACKEND_RUNTIME_DIR}/entry_args.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_ASSERT "${WIO_BACKEND_RUNTIME_DIR}/std_assert.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_CONSOLE "${WIO_BACKEND_RUNTIME_DIR}/std_console.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_CONVERT "${WIO_BACKEND_RUNTIME_DIR}/std_convert.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_FS "${WIO_BACKEND_RUNTIME_DIR}/std_fs.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_HASH "${WIO_BACKEND_RUNTIME_DIR}/std_hash.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_MATH "${WIO_BACKEND_RUNTIME_DIR}/std_math.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_NET "${WIO_BACKEND_RUNTIME_DIR}/std_net.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_IO "${WIO_BACKEND_RUNTIME_DIR}/std_io.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_PROCESS "${WIO_BACKEND_RUNTIME_DIR}/std_process.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_RANDOM "${WIO_BACKEND_RUNTIME_DIR}/std_random.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_REGEX "${WIO_BACKEND_RUNTIME_DIR}/std_regex.o")
set(WIO_BACKEND_RUNTIME_OBJ_STD_TIME "${WIO_BACKEND_RUNTIME_DIR}/std_time.o")
set(WIO_BACKEND_RUNTIME_OBJ_UTF8PROC "${WIO_BACKEND_RUNTIME_DIR}/utf8proc.o")

file(MAKE_DIRECTORY "${WIO_BACKEND_RUNTIME_DIR}")

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/WioBackendRuntimeProfile.cmake")
# The backend archive is shared by all host configurations in this build tree.
# Select its own profile explicitly rather than letting the last host config win.
set(WIO_BACKEND_RUNTIME_PROFILE "Release" CACHE STRING "Build profile of the generated-program runtime archive, independent of the host configuration")
set_property(CACHE WIO_BACKEND_RUNTIME_PROFILE PROPERTY STRINGS Release Debug RelWithDebInfo MinSizeRel)
wio_backend_runtime_profile_flags("${WIO_BACKEND_RUNTIME_PROFILE}" WIO_BACKEND_RUNTIME_PROFILE_ARGS)
if(NOT WIN32)
    list(APPEND WIO_BACKEND_RUNTIME_PROFILE_ARGS -fPIC)
endif()
set(WIO_BACKEND_RUNTIME_PROFILE_FILE "${WIO_BACKEND_RUNTIME_DIR}/build-profile.txt")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/backend-runtime-profile.txt.in"
    "${WIO_BACKEND_RUNTIME_PROFILE_FILE}" @ONLY)
set(WIO_BACKEND_RUNTIME_COMPILE_ARGS -std=c++20 ${WIO_BACKEND_RUNTIME_PROFILE_ARGS})
message(STATUS "Backend runtime profile: ${WIO_BACKEND_RUNTIME_PROFILE} (${WIO_BACKEND_RUNTIME_PROFILE_ARGS})")

add_library(wio_runtime_headers INTERFACE)
target_include_directories(wio_runtime_headers INTERFACE "${WIO_RUNTIME_INCLUDE_DIR}")
target_sources(wio_runtime_headers INTERFACE ${WIO_RUNTIME_HEADERS})

# Host-side runtime primitives used by the stage-0 executable before a Wio
# program can run. Generated Wio binaries continue to use wio_runtime_backend.
add_library(wio_runtime_host STATIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src/entry_args.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/std_process.cpp"
)
target_include_directories(wio_runtime_host PUBLIC "${WIO_RUNTIME_INCLUDE_DIR}")

if(BUILD_TESTING)
    add_executable(wio_console_exact_bytes_test "${CMAKE_SOURCE_DIR}/tests/console_exact_bytes_test.cpp")
    target_include_directories(wio_console_exact_bytes_test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(wio_console_exact_bytes_test PRIVATE wio_runtime_host)
    add_test(NAME wio_console_exact_bytes COMMAND wio_console_exact_bytes_test)
    set_tests_properties(wio_console_exact_bytes PROPERTIES LABELS "runtime;console;correctness" TIMEOUT 30)

    add_executable(wio_nullable_opaque_borrow_wire_test "${CMAKE_SOURCE_DIR}/tests/nullable_opaque_borrow_wire_test.cpp")
    target_include_directories(wio_nullable_opaque_borrow_wire_test PRIVATE "${CMAKE_SOURCE_DIR}/sdk/include")
    target_link_libraries(wio_nullable_opaque_borrow_wire_test PRIVATE wio_runtime_host)
    add_test(NAME wio_nullable_opaque_borrow_wire COMMAND wio_nullable_opaque_borrow_wire_test)
    set_tests_properties(wio_nullable_opaque_borrow_wire PROPERTIES LABELS "runtime;native;abi;nullable;borrow" TIMEOUT 30)
endif()
if(WIN32)
    target_link_libraries(wio_runtime_host PUBLIC advapi32 shell32)
endif()
set_target_properties(wio_runtime_host PROPERTIES FOLDER "runtime")

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_ENTRY_ARGS}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/entry_args.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_ENTRY_ARGS}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/entry_args.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/entry_args.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_HASH}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_hash.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_HASH}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_hash.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_hash.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_ASSERT}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_assert.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_ASSERT}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_assert.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_assert.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
    VERBATIM
)

file(GLOB_RECURSE WIO_CONSOLE_DETAIL_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/detail/io_detail/*.h")

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_CONSOLE}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_console.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_CONSOLE}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_console.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/detail/io_detail/io_helpers.h"
        ${WIO_CONSOLE_DETAIL_HEADERS}
        "${WIO_RUNTIME_INCLUDE_DIR}/std_console.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_CONVERT}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_convert.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_CONVERT}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_convert.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_convert.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/float_parse.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_FS}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_fs.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_FS}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_fs.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_fs.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_MATH}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_math.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_MATH}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_math.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_math.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_NET}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_net.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_NET}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_net.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_net.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_IO}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_io.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_IO}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_io.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_io.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/io_errors.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_PROCESS}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_process.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_PROCESS}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_process.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_process.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/detail/owned_process.h"
        "${WIO_RUNTIME_INCLUDE_DIR}/exception.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_RANDOM}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_random.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_RANDOM}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_random.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_random.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_REGEX}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_regex.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_REGEX}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_regex.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_regex.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_STD_TIME}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        ${WIO_BACKEND_RUNTIME_COMPILE_ARGS}
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/std_time.cpp"
        -o "${WIO_BACKEND_RUNTIME_OBJ_STD_TIME}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/std_time.cpp"
        "${WIO_RUNTIME_INCLUDE_DIR}/std_time.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_OBJ_UTF8PROC}"
    COMMAND
        ${WIO_BACKEND_CXX_COMPILER}
        -x c
        -std=c99
        ${WIO_BACKEND_RUNTIME_PROFILE_ARGS}
        -DUTF8PROC_STATIC
        -I "${WIO_RUNTIME_INCLUDE_DIR}"
        -I "${CMAKE_CURRENT_SOURCE_DIR}/src/third_party/utf8proc"
        -c "${CMAKE_CURRENT_SOURCE_DIR}/src/third_party/utf8proc/utf8proc.c"
        -o "${WIO_BACKEND_RUNTIME_OBJ_UTF8PROC}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_PROFILE_FILE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/third_party/utf8proc/utf8proc.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/third_party/utf8proc/utf8proc_data.c"
        "${WIO_RUNTIME_INCLUDE_DIR}/utf8proc.h"
    VERBATIM
)

add_custom_command(
    OUTPUT
        "${WIO_BACKEND_RUNTIME_LIB}"
    COMMAND
        ${WIO_BACKEND_AR}
        rcs
        "${WIO_BACKEND_RUNTIME_LIB}"
        "${WIO_BACKEND_RUNTIME_OBJ_ENTRY_ARGS}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_ASSERT}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_CONSOLE}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_CONVERT}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_FS}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_HASH}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_MATH}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_NET}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_IO}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_PROCESS}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_RANDOM}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_REGEX}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_TIME}"
        "${WIO_BACKEND_RUNTIME_OBJ_UTF8PROC}"
    DEPENDS
        "${WIO_BACKEND_RUNTIME_OBJ_ENTRY_ARGS}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_ASSERT}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_CONSOLE}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_CONVERT}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_FS}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_HASH}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_MATH}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_NET}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_IO}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_PROCESS}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_RANDOM}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_REGEX}"
        "${WIO_BACKEND_RUNTIME_OBJ_STD_TIME}"
        "${WIO_BACKEND_RUNTIME_OBJ_UTF8PROC}"
    VERBATIM
)

add_custom_target(wio_runtime_backend ALL
    DEPENDS "${WIO_BACKEND_RUNTIME_LIB}"
)

set(WIO_BACKEND_RUNTIME_LIBRARY "${WIO_BACKEND_RUNTIME_LIB}" CACHE INTERNAL "Backend-compatible Wio runtime library")

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../libs/wio-paths/include/wio/physical_path.h"
    DESTINATION runtime/include/wio)
install(DIRECTORY "${WIO_RUNTIME_INCLUDE_DIR}/"
    DESTINATION runtime/include
)

install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/third_party/utf8proc/LICENSE.md"
              "${CMAKE_CURRENT_SOURCE_DIR}/third_party/utf8proc/README.md"
    DESTINATION runtime/third_party/utf8proc
)

install(FILES "${WIO_BACKEND_RUNTIME_LIB}"
    DESTINATION runtime/lib
)
install(FILES "${WIO_BACKEND_RUNTIME_PROFILE_FILE}" DESTINATION runtime/lib)

if(BUILD_TESTING)
    add_executable(wio_module_globals_lifetime_test
        "${CMAKE_SOURCE_DIR}/tests/module_globals_lifetime_test.cpp"
    )
    target_include_directories(wio_module_globals_lifetime_test PRIVATE
        "${WIO_RUNTIME_INCLUDE_DIR}" "${CMAKE_SOURCE_DIR}/sdk/include"
    )
    if(NOT WIN32)
        target_link_libraries(wio_module_globals_lifetime_test PRIVATE pthread)
    endif()
    add_test(NAME wio_module_globals_lifetime COMMAND wio_module_globals_lifetime_test)
    set_tests_properties(wio_module_globals_lifetime PROPERTIES
        TIMEOUT 30 LABELS "runtime;interop;lifecycle;module"
    )

    add_executable(wio_runtime_unicode_grapheme_test
        "${CMAKE_SOURCE_DIR}/tests/runtime_unicode_grapheme_test.cpp"
    )
    target_include_directories(wio_runtime_unicode_grapheme_test PRIVATE
        "${WIO_RUNTIME_INCLUDE_DIR}"
    )
    add_test(NAME wio_runtime_unicode_grapheme COMMAND wio_runtime_unicode_grapheme_test)

    add_executable(wio_async_runtime_stress
        "${CMAKE_SOURCE_DIR}/tests/async_runtime_stress.cpp"
    )
    target_include_directories(wio_async_runtime_stress PRIVATE
        "${WIO_RUNTIME_INCLUDE_DIR}"
    )
    if(NOT WIN32)
        target_link_libraries(wio_async_runtime_stress PRIVATE pthread)
    endif()
    add_test(NAME wio_async_runtime_stress COMMAND wio_async_runtime_stress)
    set_property(TEST wio_async_runtime_stress APPEND PROPERTY LABELS freeze)
    set_tests_properties(wio_async_runtime_stress PROPERTIES
        TIMEOUT 30
        LABELS "async;runtime;freeze"
    )

    add_executable(wio_async_main_runtime_stress
        "${CMAKE_SOURCE_DIR}/tests/async_main_runtime_stress.cpp"
    )
    target_include_directories(wio_async_main_runtime_stress PRIVATE
        "${WIO_RUNTIME_INCLUDE_DIR}"
    )
    if(NOT WIN32)
        target_link_libraries(wio_async_main_runtime_stress PRIVATE pthread)
    endif()
    add_test(NAME wio_async_main_runtime_stress COMMAND wio_async_main_runtime_stress)
    set_property(TEST wio_async_main_runtime_stress APPEND PROPERTY LABELS freeze)
    set_tests_properties(wio_async_main_runtime_stress PROPERTIES
        TIMEOUT 30
        LABELS "async;runtime;main;freeze"
        ENVIRONMENT "WIO_ASYNC_WORKERS=2"
    )

    add_executable(wio_async_scheduler_config_test
        "${CMAKE_SOURCE_DIR}/tests/async_scheduler_config_test.cpp"
    )
    target_include_directories(wio_async_scheduler_config_test PRIVATE
        "${WIO_RUNTIME_INCLUDE_DIR}"
    )
    if(NOT WIN32)
        target_link_libraries(wio_async_scheduler_config_test PRIVATE pthread)
    endif()
    add_test(NAME wio_async_scheduler_config COMMAND wio_async_scheduler_config_test)
    set_tests_properties(wio_async_scheduler_config PROPERTIES
        TIMEOUT 15
        LABELS "async;runtime;configuration;freeze"
    )

    add_executable(wio_async_scope_runtime_stress
        "${CMAKE_SOURCE_DIR}/tests/async_scope_runtime_stress.cpp"
    )
    target_include_directories(wio_async_scope_runtime_stress PRIVATE
        "${WIO_RUNTIME_INCLUDE_DIR}"
    )
    if(NOT WIN32)
        target_link_libraries(wio_async_scope_runtime_stress PRIVATE pthread)
    endif()
    add_test(NAME wio_async_scope_runtime_stress COMMAND wio_async_scope_runtime_stress)
    set_tests_properties(wio_async_scope_runtime_stress PROPERTIES
        TIMEOUT 30
        LABELS "async;runtime;structure;freeze"
    )

    add_executable(wio_process_runtime_stress
        "${CMAKE_SOURCE_DIR}/tests/process_runtime_stress.cpp"
    )
    target_link_libraries(wio_process_runtime_stress PRIVATE wio_runtime_host)
    if(NOT WIN32)
        target_link_libraries(wio_process_runtime_stress PRIVATE pthread)
    endif()
    add_test(NAME wio_process_runtime_stress COMMAND wio_process_runtime_stress)
    set_tests_properties(wio_process_runtime_stress PROPERTIES
        TIMEOUT 30
        LABELS "async;process;runtime;ownership"
    )
    add_executable(wio_process_utf8_project_test "${CMAKE_SOURCE_DIR}/tests/process_utf8_project_test.cpp")
    target_link_libraries(wio_process_utf8_project_test PRIVATE wio_runtime_host)
    add_test(NAME wio_process_utf8_project COMMAND wio_process_utf8_project_test "${CMAKE_BINARY_DIR}/process-utf8-project")
    set_tests_properties(wio_process_utf8_project PROPERTIES
        TIMEOUT 30 LABELS "process;runtime;unicode;project;release-gate"
        ENVIRONMENT "WIO_UTF8_ARG=must-not-expand")
endif()
