#include "wio/wir/lowering_pipeline.h"
#include "wio/codegen/wir_cpp_backend.h"
#include "wio/bytecode/compiler.h"
#include "wio/bytecode/verifier.h"

#include <iostream>

int main()
{
    using namespace wio;
    wir::typed::Module module;
    module.name = "ir-only-library";
    module.contract.kind = wir::ModuleKind::WioLibrary;
    module.contract.logicalName = module.name;
    module.contract.stableKey = "library:" + module.name;
    module.contract.stableId = wir::stableModuleHash(module.contract.stableKey);
    module.contract.callTable.stableId = wir::stableModuleHash(module.contract.stableKey + ":sdk-call-table:v" +
                                                               std::to_string(wir::ModuleAbiDescriptorVersion));
    auto lowered = wir::LoweringPipeline{}.lower(std::move(module));
    if (!lowered.succeeded())
    {
        for (const auto& d : lowered.diagnostics())
            std::cerr << d.code << ": " << d.message << '\n';
        return 1;
    }
    auto cpp = codegen::WirCppBackend{}.generate(lowered.module(), {.emitMain = false});
    auto bytes = bytecode::Compiler{}.compile(lowered.module());
    if (!cpp.succeeded() || !bytes.succeeded() || !bytecode::Verifier{}.verify(bytes.module()).succeeded())
        return 2;
    std::cout << "ir-only: model/lowering/C++/bytecode link without frontend or driver\n";
    return 0;
}
