# Value-only WIR models/verifiers and backend passes. These targets never
# depend on the CLI driver, VM execution engine or native compiler process.
set(pipeline_src "${CMAKE_CURRENT_SOURCE_DIR}/src/wio_compiler")
function(wio_pipeline_stage target)
    add_library(${target} STATIC ${ARGN})
    target_link_libraries(${target} PUBLIC wio_source)
    target_compile_definitions(${target} PRIVATE WIO_BUILD _CRT_SECURE_NO_WARNINGS)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>)
    set_target_properties(${target} PROPERTIES FOLDER "compiler/pipeline")
    set(WIO_PIPELINE_SOURCES ${WIO_PIPELINE_SOURCES} ${ARGN} PARENT_SCOPE)
endfunction()

wio_pipeline_stage(wio_wir_core
    "${pipeline_src}/wir/type.cpp" "${pipeline_src}/wir/module.cpp"
    "${pipeline_src}/wir/native_abi_plan.cpp" "${pipeline_src}/wir/native_abi_types.cpp")
wio_pipeline_stage(wio_typed_wir_model
    "${pipeline_src}/wir/typed_ir.cpp" "${pipeline_src}/wir/typed_ir_verifier.cpp"
    "${pipeline_src}/wir/typed_ir_printer.cpp")
target_link_libraries(wio_typed_wir_model PUBLIC wio_wir_core)
wio_pipeline_stage(wio_lowered_wir_model
    "${pipeline_src}/wir/lowered_ir.cpp" "${pipeline_src}/wir/lowered_ir_verifier.cpp"
    "${pipeline_src}/wir/lowered_ir_printer.cpp" "${pipeline_src}/wir/hierarchy_lowering.cpp")
target_link_libraries(wio_lowered_wir_model PUBLIC wio_typed_wir_model)
wio_pipeline_stage(wio_typed_wir "${pipeline_src}/wir/typed_ir_builder.cpp")
target_link_libraries(wio_typed_wir PUBLIC wio_typed_wir_model wio_frontend coco)
wio_pipeline_stage(wio_lowered_wir
    "${pipeline_src}/wir/lowering_pipeline.cpp" "${pipeline_src}/wir/generic_specializer.cpp"
    "${pipeline_src}/wir/canonical_optimizer.cpp"
    "${pipeline_src}/wir/formatting_call_lowerer.cpp" "${pipeline_src}/wir/numeric_append_optimizer.cpp")
target_link_libraries(wio_lowered_wir PUBLIC wio_lowered_wir_model wio_common coco)

wio_pipeline_stage(wio_bytecode_compiler
    "${pipeline_src}/bytecode/compiler.cpp" "${pipeline_src}/bytecode/enum_encoding.cpp")
target_link_libraries(wio_bytecode_compiler PUBLIC wio_lowered_wir_model wio_bytecode_core)
file(GLOB pipeline_cpp CONFIGURE_DEPENDS "${pipeline_src}/codegen/wir_*.cpp")
list(REMOVE_ITEM pipeline_cpp "${pipeline_src}/codegen/wir_native_requirements.cpp")
wio_pipeline_stage(wio_cpp_backend ${pipeline_cpp})
target_link_libraries(wio_cpp_backend PUBLIC wio_lowered_wir_model wio_common coco)

wio_pipeline_stage(wio_pipeline "${pipeline_src}/pipeline/compiler_pipeline.cpp")
target_link_libraries(wio_pipeline PUBLIC wio_typed_wir wio_lowered_wir wio_cpp_backend wio_bytecode_compiler)
add_library(wio::pipeline ALIAS wio_pipeline)
add_library(wio::typed_wir ALIAS wio_typed_wir)
add_library(wio::lowered_wir ALIAS wio_lowered_wir)
add_library(wio::cpp_backend ALIAS wio_cpp_backend)
add_library(wio::bytecode_compiler ALIAS wio_bytecode_compiler)

function(wio_assert_ir_graph target visited)
    if(target IN_LIST visited)
        return()
    endif()
    list(APPEND visited "${target}")
    if("wio_lowered_wir_model" IN_LIST visited AND
       target MATCHES "^(wio_lowered_wir|wio_pipeline|wio_cpp_backend|wio_bytecode_compiler)$")
        message(FATAL_ERROR "Lowered model must not link upward into passes/backends: ${visited}")
    endif()
    if(target MATCHES "^(wio_compiler|wio_frontend|wio_sema|wio_ast|wio_typed_wir|wio_native_driver|wio_runtime.*|wio_vm.*|argonaut)$")
        message(FATAL_ERROR "Backend-neutral stage dependency violation: ${visited}")
    endif()
    foreach(link_property IN ITEMS LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
        get_target_property(stage_links ${target} ${link_property})
        foreach(stage_link IN LISTS stage_links)
            if(TARGET ${stage_link})
                wio_assert_ir_graph("${stage_link}" "${visited}")
            endif()
        endforeach()
    endforeach()
endfunction()
foreach(stage IN ITEMS wio_wir_core wio_typed_wir_model wio_lowered_wir_model wio_lowered_wir wio_cpp_backend wio_bytecode_compiler)
    wio_assert_ir_graph("${stage}" "")
endforeach()
list(REMOVE_ITEM WIO_SOURCES ${WIO_PIPELINE_SOURCES})

if(BUILD_TESTING)
    add_executable(wio_lowered_model_consumer_test "${CMAKE_SOURCE_DIR}/tests/lowered_model_consumer_test.cpp")
    target_link_libraries(wio_lowered_model_consumer_test PRIVATE wio_lowered_wir_model)
    add_test(NAME wio_lowered_model_consumer COMMAND wio_lowered_model_consumer_test)
    set_tests_properties(wio_lowered_model_consumer PROPERTIES TIMEOUT 60 LABELS "pipeline;isolation;stage-boundary;wir")

    add_executable(wio_pipeline_api_test "${CMAKE_SOURCE_DIR}/tests/pipeline_api_test.cpp")
    target_link_libraries(wio_pipeline_api_test PRIVATE wio_pipeline)
    if(NOT WIN32)
        target_link_libraries(wio_pipeline_api_test PRIVATE pthread)
    endif()
    add_test(NAME wio_pipeline_api COMMAND wio_pipeline_api_test)
    set_tests_properties(wio_pipeline_api PROPERTIES TIMEOUT 60 LABELS "pipeline;ownership;isolation;stage-boundary")
endif()
