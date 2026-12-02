#include "wio/lexer/lexer.h"
#include "wio/parser/parser.h"
#include "wio/sema/analyzer.h"
#include "wio/wir/lowering_pipeline.h"
#include "wio/wir/typed_ir_builder.h"
#include "wio/wir/typed_ir_verifier.h"

#include <algorithm>
#include <iostream>

namespace
{
    bool expect(bool condition, const char* message)
    {
        if (!condition)
            std::cerr << message << '\n';
        return condition;
    }

    wio::wir::typed::Module emptyArrayModule()
    {
        using namespace wio::wir;
        typed::Module module;
        module.name = "empty-pack-array";
        module.contract.logicalName = module.name;
        module.contract.stableKey = "program:" + module.name;
        module.contract.stableId = stableModuleHash(module.contract.stableKey);
        module.contract.callTable.stableId = stableModuleHash(module.contract.stableKey + ":sdk-call-table:v" +
                                                              std::to_string(ModuleAbiDescriptorVersion));
        Type pack{.kind = TypeKind::PackStorage,
                  .ownership = OwnershipModel::OwnedValue,
                  .cleanup = CleanupKind::DestroyValue};
        const TypeId storage = module.types.intern(std::move(pack));
        typed::Function function;
        function.id = FunctionId{0};
        function.name = "Empty";
        function.returnType = storage;
        function.callableType = module.types.intern(Type{.kind = TypeKind::Function, .arguments = {storage}});
        typed::BasicBlock block;
        block.id = BlockId{0};
        block.instructions = {typed::Instruction{.opcode = typed::Opcode::IntrinsicCall,
                                                 .result = ValueId{0},
                                                 .resultType = storage,
                                                 .selector = "Array",
                                                 .intrinsicFamily = IntrinsicFamily::Pack,
                                                 .targetType = storage,
                                                 .resultOwnership = typed::ValueOwnership::Owned},
                              typed::Instruction{.opcode = typed::Opcode::Return, .operands = {ValueId{0}}}};
        function.blocks.push_back(std::move(block));
        module.functions.push_back(std::move(function));
        return module;
    }
} // namespace

int main()
{
    using namespace wio;
    using namespace wio::wir;
    bool ok = true;
    auto empty = emptyArrayModule();
    const auto emptyVerification = typed::Verifier{}.verify(empty);
    for (const auto& diagnostic : emptyVerification.diagnostics())
        std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
    ok &= expect(emptyVerification.succeeded(), "Concrete empty pack Array must verify");
    auto malformed = empty;
    auto& instruction = malformed.functions.front().blocks.front().instructions.front();
    instruction.intrinsicFamily = IntrinsicFamily::String;
    ok &= expect(!typed::Verifier{}.verify(malformed).succeeded(), "Other zero-operand intrinsics remain invalid");
    malformed = empty;
    Type nonempty = malformed.types.get(malformed.functions.front().returnType);
    nonempty.arguments = {malformed.types.i32Type()};
    malformed.functions.front().blocks.front().instructions.front().targetType = malformed.types.intern(nonempty);
    ok &= expect(!typed::Verifier{}.verify(malformed).succeeded(), "Missing elements cannot construct nonempty packs");
    malformed = empty;
    Type symbolic = malformed.types.get(malformed.functions.front().returnType);
    symbolic.name = "Values";
    malformed.functions.front().blocks.front().instructions.front().targetType = malformed.types.intern(symbolic);
    ok &= expect(!typed::Verifier{}.verify(malformed).succeeded(), "Unknown packs are not concrete empty packs");

    Lexer lexer(R"wio(
object Box<Values...>
{
    public pack data: Values...;
    public fn OnConstruct(values: Values...) { self.data = values.array; }
    public fn Count() -> usize { return self.data.size; }
    public fn First() -> Values[0usize] { return self.data[0usize]; }
    public fn Second() -> Values[1usize] { return self.data[1usize]; }
    public fn Last() -> Values[Values.size - 1usize] { return self.data[self.data.size - 1usize]; }
    public fn Nested() -> Values[1usize][] { return [self.data[1usize]]; }
}
fn Entry() -> i32
{
    let empty = Box();
    let single = Box<i32>(1);
    let pair = Box<i32, string>(2, "two");
    return empty.Count() == 0usize and single.First() == 1 and pair.Second() == "two" ? 0 : 1;
}
)wio",
                "short-pack-layout.wio");
    Parser parser(lexer.lex());
    const auto program = parser.parseProgram();
    sema::SemanticAnalyzer analyzer;
    analyzer.analyze(program);
    auto build = typed::Builder{}.build(program);
    for (const auto& diagnostic : build.diagnostics())
        std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
    if (!expect(build.succeeded(), "Short pack source must build Typed WIR"))
        return 1;
    const auto lowered = LoweringPipeline{}.lower(build.module());
    for (const auto& diagnostic : lowered.diagnostics())
        std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
    if (!expect(lowered.succeeded(), "Short pack layouts must lower canonically"))
        return 1;
    unsigned concrete = 0;
    unsigned reflected = 0;
    const auto& module = lowered.module();
    for (std::size_t index = 0; index < module.types.size(); ++index)
    {
        const TypeId id{static_cast<TypeId::ValueType>(index)};
        const auto& type = module.types.get(id);
        if (type.kind != TypeKind::Named || type.name != "Box" ||
            (!type.arguments.empty() && module.types.get(type.arguments.back()).kind == TypeKind::GenericParameterPack))
            continue;
        ++concrete;
        for (const auto& method : type.methods)
        {
            const auto* original = build.module().types.tryGet(id);
            const auto previous =
                original ? std::ranges::find(original->methods, method.name, &MethodLayout::name) : type.methods.end();
            ok &= expect(original && previous != original->methods.end() && previous->slot == method.slot,
                         "Applicable member slot identities must not change during specialization");
            const bool positional = method.name == "First" || method.name == "Last";
            const bool second = method.name == "Second" || method.name == "Nested";
            ok &= expect(!((type.arguments.empty() && positional) || (type.arguments.size() < 2 && second)),
                         "Unavailable signatures must not remain in concrete method layouts");
        }
        for (const auto& entry : type.dispatchEntries)
            ok &= expect(std::ranges::any_of(type.methods,
                                             [&](const MethodLayout& method) { return method.slot == entry.slot; }),
                         "Dispatch slots must reference retained methods without slot renumbering");
        for (const auto& descriptor : module.contract.reflection)
            if (descriptor.type == id)
            {
                ++reflected;
                for (const auto& method : descriptor.methods)
                    ok &= expect(std::ranges::any_of(type.methods, [&](const MethodLayout& layout)
                                                     { return layout.slot == method.slot; }),
                                 "Reflection must not expose removed signatures");
            }
    }
    ok &= expect(concrete >= 3, "Empty, singleton and multi-element layouts must be observed");
    ok &= expect(reflected >= 3, "Concrete pack reflection descriptors must be checked");
    return ok ? 0 : 1;
}
