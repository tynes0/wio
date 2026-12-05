# Runtime-only wire model. Keep WIR conversion/enum encoders in the compiler.
set(WIO_BYTECODE_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/src/wio_compiler/bytecode/codec.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/src/wio_compiler/bytecode/module.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/src/wio_compiler/bytecode/format.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/src/wio_compiler/bytecode/verifier.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/src/wio_compiler/bytecode/disassembler.cpp")
add_library(wio_bytecode_core STATIC ${WIO_BYTECODE_CORE_SOURCES})
add_library(wio-bytecode-core ALIAS wio_bytecode_core)
target_compile_features(wio_bytecode_core PUBLIC cxx_std_20)
target_include_directories(wio_bytecode_core PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include>"
    "$<INSTALL_INTERFACE:include>")
set_target_properties(wio_bytecode_core PROPERTIES FOLDER "runtime" POSITION_INDEPENDENT_CODE ON)
install(TARGETS wio_bytecode_core EXPORT WioVmRuntimeTargets ARCHIVE DESTINATION lib COMPONENT WioVmRuntime)
install(FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include/wio/bytecode/codec.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include/wio/bytecode/module.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include/wio/bytecode/contract.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include/wio/bytecode/format.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include/wio/bytecode/verifier.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/../compiler/include/wio/bytecode/disassembler.h"
    DESTINATION include/wio/bytecode COMPONENT WioVmRuntime)
