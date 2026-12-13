#include "wio/wir/hierarchy_lowering.h"
#include "wio/wir/lowered_ir_verifier.h"

#include <algorithm>
#include <iostream>

int main()
{
    using namespace wio::wir;
    lowered::Module module;
    module.name = "standalone-model";
    module.contract.kind = ModuleKind::WioLibrary;
    module.contract.logicalName = module.name;
    module.contract.stableKey = "library:" + module.name;
    module.contract.stableId = stableModuleHash(module.contract.stableKey);
    module.contract.callTable.stableId = stableModuleHash(
        module.contract.stableKey + ":sdk-call-table:v" + std::to_string(ModuleAbiDescriptorVersion));

    const auto base = module.types.intern({.kind = TypeKind::Named, .name = "Base", .nominalKind = NominalKind::Object});
    const auto derived = module.types.intern(
        {.kind = TypeKind::Named, .name = "Derived", .nominalKind = NominalKind::Object, .baseTypes = {base}});
    if (!lowerHierarchy(module).empty())
        return 1;

    const auto valid = lowered::Verifier{}.verify(module);
    if (!valid.succeeded())
    {
        for (const auto& diagnostic : valid.diagnostics())
            std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        return 2;
    }

    // Exercise the verifier's recomputation, not just the helper's direct symbol.
    module.types.getMutable(derived).castTypes = {derived};
    const auto invalid = lowered::Verifier{}.verify(module);
    if (std::ranges::none_of(invalid.diagnostics(), [](const auto& diagnostic) { return diagnostic.code == "LIR1530"; }))
        return 3;

    std::cout << "Lowered model validates hierarchy without a lowering pass, frontend, backend or driver dependency.\n";
    return 0;
}
