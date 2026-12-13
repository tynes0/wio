#include "wio/codegen/wir_cpp_backend.h"
#include "wio/codegen/wir_cpp_text.h"
#include "wio/wir/generic_specializer.h"
#include "wio/wir/hierarchy_lowering.h"
#include "wio/lexer/lexer.h"
#include "wio/parser/parser.h"
#include "wio/sema/analyzer.h"
#include "wio/common/logger.h"
#include "wio/wir/lowered_ir_printer.h"
#include "wio/wir/lowered_ir_verifier.h"
#include "wio/wir/lowering_pipeline.h"
#include "wio/wir/typed_ir_builder.h"
#include "wio/wir/typed_ir_printer.h"

#include <chrono>
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>

#ifndef WIO_TEST_CXX_COMPILER
#define WIO_TEST_CXX_COMPILER "c++"
#endif
#ifndef WIO_TEST_RUNTIME_INCLUDE
#define WIO_TEST_RUNTIME_INCLUDE "runtime/include"
#endif
#ifndef WIO_TEST_CXX_COMPILER_ID
#define WIO_TEST_CXX_COMPILER_ID ""
#endif

namespace
{
    bool expect(const bool condition, const char* message)
    {
        if (condition) return true;
        std::cerr << message << '\n';
        return false;
    }

    void initializeContract(wio::wir::lowered::Module& module, const std::string& name)
    {
        module.name = name;
        module.contract.logicalName = name;
        module.contract.stableKey = "program:" + name;
        module.contract.stableId = wio::wir::stableModuleHash(module.contract.stableKey);
        module.contract.callTable.stableId = wio::wir::stableModuleHash(
            module.contract.stableKey + ":sdk-call-table:v" +
            std::to_string(wio::wir::ModuleAbiDescriptorVersion));
    }

    wio::wir::lowered::Module makeExecutableModule()
    {
        using namespace wio::wir;
        namespace lowered = wio::wir::lowered;

        lowered::Module module;
        initializeContract(module, "wir-cpp-backend-test");
        const TypeId u32Type = module.types.intern(Type{.kind = TypeKind::U32});
        const TypeId enumType = module.types.internNominal(Type{
            .kind = TypeKind::Named,
            .name = "State",
            .nominalKind = NominalKind::Enum,
            .enumUnderlyingType = module.types.i32Type(),
            .enumCases = {{"Idle", 0}, {"Ready", 7}}
        });
        const TypeId flagsetType = module.types.internNominal(Type{
            .kind = TypeKind::Named,
            .name = "Permission",
            .nominalKind = NominalKind::Flagset,
            .enumUnderlyingType = u32Type,
            .enumCases = {{"None", 0}, {"Read", 1}, {"Write", 2}}
        });
        lowered::Function entry;
        entry.id = FunctionId{0};
        entry.name = "Entry";
        entry.returnType = module.types.i32Type();
        entry.callableType = module.types.intern(Type{
            .kind = TypeKind::Function,
            .arguments = {module.types.i32Type()},
            .ownership = OwnershipModel::ReferenceCounted,
            .cleanup = CleanupKind::ReleaseReference
        });
        lowered::BasicBlock block;
        block.id = BlockId{0};
        block.name = "entry";
        block.instructions = {
            lowered::Instruction{
                .opcode = lowered::Opcode::Constant,
                .result = ValueId{0},
                .resultType = module.types.i32Type(),
                .literal = std::int64_t{4}
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::Constant,
                .result = ValueId{1},
                .resultType = module.types.i32Type(),
                .literal = std::int64_t{5}
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::Binary,
                .result = ValueId{2},
                .resultType = module.types.i32Type(),
                .operands = {ValueId{0}, ValueId{1}},
                .binaryOperator = typed::BinaryOperator::Add
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::EnumConstant,
                .result = ValueId{3},
                .resultType = enumType,
                .selector = "Ready",
                .intrinsicFamily = IntrinsicFamily::Enum,
                .targetType = enumType
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::IntrinsicCall,
                .result = ValueId{4},
                .resultType = module.types.stringType(),
                .operands = {ValueId{3}},
                .selector = "Name",
                .signatureTypes = {enumType},
                .intrinsicFamily = IntrinsicFamily::Enum,
                .targetType = enumType
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::EnumConstant,
                .result = ValueId{5},
                .resultType = flagsetType,
                .selector = "Read",
                .intrinsicFamily = IntrinsicFamily::Flagset,
                .targetType = flagsetType
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::EnumConstant,
                .result = ValueId{6},
                .resultType = flagsetType,
                .selector = "Write",
                .intrinsicFamily = IntrinsicFamily::Flagset,
                .targetType = flagsetType
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::Binary,
                .result = ValueId{7},
                .resultType = flagsetType,
                .operands = {ValueId{5}, ValueId{6}},
                .binaryOperator = typed::BinaryOperator::BitwiseOr
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::IntrinsicCall,
                .result = ValueId{8},
                .resultType = module.types.boolType(),
                .operands = {ValueId{7}, ValueId{5}},
                .selector = "Has",
                .signatureTypes = {flagsetType, flagsetType},
                .intrinsicFamily = IntrinsicFamily::Flagset,
                .targetType = flagsetType
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::Return,
                .operands = {ValueId{2}}
            }
        };
        entry.blocks.push_back(std::move(block));
        module.functions.push_back(std::move(entry));
        return module;
    }

    wio::wir::lowered::Module makeUnsupportedModule()
    {
        using namespace wio::wir;
        namespace lowered = wio::wir::lowered;

        lowered::Module module;
        initializeContract(module, "wir-cpp-unsupported-test");
        const TypeId arrayType = module.types.intern(Type{
            .kind = TypeKind::Array,
            .arguments = {module.types.i32Type()},
            .ownership = OwnershipModel::OwnedValue,
            .cleanup = CleanupKind::DestroyValue
        });
        const TypeId iteratorType = module.types.intern(Type{
            .kind = TypeKind::Iterator,
            .arguments = {module.types.i32Type()}
        });
        lowered::Function entry;
        entry.id = FunctionId{0};
        entry.name = "Entry";
        entry.returnType = module.types.i32Type();
        entry.callableType = module.types.intern(Type{
            .kind = TypeKind::Function,
            .arguments = {module.types.i32Type()},
            .ownership = OwnershipModel::ReferenceCounted,
            .cleanup = CleanupKind::ReleaseReference
        });
        lowered::BasicBlock block;
        block.id = BlockId{0};
        block.name = "entry";
        block.instructions = {
            lowered::Instruction{
                .opcode = lowered::Opcode::ArrayCreate,
                .result = ValueId{0},
                .resultType = arrayType,
                .storageClass = lowered::StorageClass::Heap,
                .escapeClass = lowered::EscapeClass::Local
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::IntrinsicCall,
                .result = ValueId{1},
                .resultType = iteratorType,
                .operands = {ValueId{0}},
                .selector = "UnsupportedOperation",
                .signatureTypes = {arrayType},
                .intrinsicFamily = IntrinsicFamily::Array,
                .targetType = arrayType
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::Constant,
                .result = ValueId{2},
                .resultType = module.types.i32Type(),
                .literal = std::int64_t{0}
            },
            lowered::Instruction{
                .opcode = lowered::Opcode::Return,
                .operands = {ValueId{2}}
            }
        };
        entry.blocks.push_back(std::move(block));
        module.functions.push_back(std::move(entry));
        return module;
    }

    std::optional<wio::wir::lowered::Module> makeLanguageSurfaceModule(const std::string& customSource = {},
        wio::wir::typed::Module* sourceModule = nullptr, const bool standaloneAsync = false, const bool library = false)
    {
        using namespace wio;
        Lexer lexer(
            customSource.empty() ? R"WIO(
realm Std {
    object Option<T> {
        private present: bool;
        private value: T;
        OnConstruct(value: T) { self.present = true; self.value = value; }
        OnConstruct() { self.present = false; }
    }
    component ResultError {
        public code: i32;
        fn operator==(right: ResultError) -> bool { return self.code == right.code; }
    }
    object Result<T> {
        private ok: bool;
        private value: T;
        private error: ResultError;
        OnConstruct(value: T) { self.ok = true; self.value = value; }
        OnConstruct(error: ResultError) { self.ok = false; self.error = error; }
    }
}
enum State { Idle = 0, Ready = 7 };
flagset Permission { None = 0u32, Read = 1u32, Write = 1u32 << 1u32 };
fn TryValue() -> Std::Result<i32> { return Std::Result<i32>(7); }
fn Forward() -> Std::Result<i32> {
    let value = TryValue?();
    return Std::Result<i32>(value + 2);
}
fn Entry() -> i32 {
    let option = Std::Option<i32>(4);
    let fromOption = match (option) { Some(value): value; None(): 0; };
    let state = State::Ready;
    let permissions = Permission::Read | Permission::Write;
    if (state.Name() == "Ready" and permissions.Has(Permission::Read)) {
        return fromOption + Forward!();
    }
    return 1;
}
)WIO" : customSource,
            "wir_cpp_backend_values.wio");
        Parser parser(lexer.lex());
        const Ref<Program> program = parser.parseProgram();
        if (standaloneAsync)
        {
            // These standalone tests do not run the project module loader. The
            // fixture supplies its explicit runtime declarations; await-main is
            // a primitive and does not need the parser's convenience import.
            std::erase_if(program->statements, [](const auto& statement) {
                const auto* use = statement ? statement->template as<UseStatement>() : nullptr;
                return use && use->isStdLib && (use->modulePath == "Async" || use->modulePath == "Time");
            });
        }
        sema::SemanticAnalyzer analyzer;
        analyzer.setCanonicalAbiExports(library);
        analyzer.analyze(program);
        if (Logger::get().getErrorCount()!=0) return std::nullopt;
        auto typed = wir::typed::Builder{}.build(program, wir::typed::BuildOptions{
            .moduleKind = library ? wir::ModuleKind::WioLibrary : wir::ModuleKind::Program });
        if (!typed.succeeded())
        {
            for (const auto& diagnostic : typed.diagnostics())
                std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
            std::cerr << wir::typed::Printer{}.print(typed.module());
            return std::nullopt;
        }
        if (sourceModule) *sourceModule = typed.module();
        auto lowered = wir::LoweringPipeline{}.lower(typed.module());
        if (!lowered.succeeded())
        {
            auto specialized = typed.module();
            const auto specializationDiagnostics = wir::GenericSpecializer{}.specialize(specialized);
            std::cerr << wir::typed::Printer{}.print(specialized);
            for (const auto& diagnostic : lowered.diagnostics())
                std::cerr << diagnostic.code << " [" << diagnostic.source.begin.toDiagnosticString()
                          << "]: " << diagnostic.message << '\n';
            std::cerr << wir::lowered::Printer{}.print(lowered.module());
            return std::nullopt;
        }
        return lowered.takeModule();
    }

    bool compileGeneratedCode(const std::string& code, const bool run = false)
    {
        namespace fs = std::filesystem;
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        const fs::path directory = fs::temp_directory_path() /
            ("wio-wir-cpp-backend-" + std::to_string(nonce));
        std::error_code error;
        fs::create_directories(directory, error);
        if (error) return false;
        const fs::path source = directory / "generated.cpp";
        const fs::path object = directory / (run ? "generated.exe" : "generated.obj");
        {
            std::ofstream stream(source, std::ios::binary);
            stream << code;
        }

        const std::string compiler = WIO_TEST_CXX_COMPILER;
        const std::string compilerId = WIO_TEST_CXX_COMPILER_ID;
        std::string command = "\"" + compiler + "\" ";
        if (compilerId == "MSVC")
        {
            command += "/nologo /std:c++20 /EHsc /c \"" + source.string() + "\" /I\"" +
                std::string(WIO_TEST_RUNTIME_INCLUDE) + "\" /Fo\"" + object.string() + "\"";
        }
        else
        {
            command += std::string("-std=c++20 ") + (run ? "" : "-c ") + "\"" + source.string() + "\" -I\"" +
                std::string(WIO_TEST_RUNTIME_INCLUDE) + "\" -I\"" + std::string(WIO_TEST_SOURCE_DIR) + "/tests/native\" -I\"" +
                std::string(WIO_TEST_SOURCE_DIR) + "/sdk/include\" -o \"" + object.string() + "\"";
            if (run) command += " -pthread \"" + std::string(WIO_TEST_RUNTIME_LIBRARY) + "\"";
        }
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        int result = std::system(command.c_str());
        if (result == 0 && run)
        {
            std::string runCommand = "\"" + object.string() + "\"";
#if defined(_WIN32)
            runCommand = "\"" + runCommand + "\"";
#endif
            result = std::system(runCommand.c_str());
            if (result != 0) std::cerr << "Generated program returned status " << result << '\n';
        }
        fs::remove_all(directory, error);
        return result == 0;
    }
}

int main(int argc, char** argv)
{
    using wio::codegen::WirCppBackend;

    if (argc == 2 && std::string(argv[1]) == "--native-only") {
        try {
            std::ifstream fixture(std::string(WIO_TEST_SOURCE_DIR) + "/tests/wir_cpp_native_run.wio");
            const std::string source{std::istreambuf_iterator<char>(fixture), std::istreambuf_iterator<char>()};
            auto module = makeLanguageSurfaceModule(source);
            if (!module) return 1;
            auto generated = WirCppBackend{}.generate(*module);
            for (const auto& d : generated.diagnostics())
                std::cerr << d.code << ": " << d.message << '\n';
            if (!generated.succeeded())
                return 1;
            std::string fail;
            for (const auto& f : module->functions)
                if (f.name == "InvokeFailure")
                    fail = "_wio_f" + std::to_string(f.id.value());
            std::string harness = "#define main native_entry\n" + generated.code() +
                                  "\n#undef main\nint main() {\n"
                                  "if (int result = native_entry()) return result;\n"
                                  "try { " +
                                  fail +
                                  "(); return 10; } catch (const std::exception& error) {\n"
                                  " if (std::string(error.what()).find(\"native failure\") == std::string::npos) "
                                  "return 11; } return 0; }\n";
            return expect(compileGeneratedCode(harness, true), "native adapters must compile and execute") ? 0 : 1;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 1;
        }
    }

    if (argc == 2 && (std::string(argv[1]) == "--sdk-only" || std::string(argv[1]) == "--application-only" ||
                      std::string(argv[1]) == "--reflection-only")) {
        try {
            const bool applicationTest = std::string(argv[1]) == "--application-only";
            const bool reflectionTest = std::string(argv[1]) == "--reflection-only";
            if (!expect(wio::codegen::WirCppText::quote("counter\nmetadata") == "\"counter\\012metadata\"",
                        "metadata quoting must preserve control characters"))
                return 1;
            namespace fs = std::filesystem;
            std::ifstream fixture(std::string(WIO_TEST_SOURCE_DIR) +
                                  (applicationTest  ? "/tests/wir_cpp_application_run.wio"
                                   : reflectionTest ? "/tests/wir_cpp_reflection_run.wio"
                                                    : "/tests/wir_cpp_sdk_module.wio"));
            const std::string source{std::istreambuf_iterator<char>(fixture), std::istreambuf_iterator<char>()};
            auto module = makeLanguageSurfaceModule(source, nullptr, true, true);
            if (!module)
                return 1;
            auto unsafe = makeLanguageSurfaceModule(
                source +
                    "\n[native, CppName(wir_native::AsyncBorrow)] fn AsyncBorrow(value: ref i32) -> coroutine<i32>;\n",
                nullptr, true, true);
            if (!unsafe)
                return 1;
            const auto rejected = WirCppBackend{}.generate(*unsafe);
            bool foundBoundaryDiagnostic = false;
            for (const auto& d : rejected.diagnostics())
                foundBoundaryDiagnostic |= d.code == "WCPP1213";
            if (!expect(!rejected.succeeded() && foundBoundaryDiagnostic,
                        "async ABI borrows must fail before native emission"))
                return 1;
            auto generated = WirCppBackend{}.generate(*module);
            for (const auto& d : generated.diagnostics())
                std::cerr << d.code << ": " << d.message << '\n';
            if (applicationTest && !generated.succeeded())
                std::cerr << wio::wir::lowered::Printer{}.print(*module);
            if (!generated.succeeded())
                return 1;
            if (applicationTest) {
                auto worker = *module;
                worker.contract.application->stages.front().affinity = wio::wir::ApplicationAffinity::Worker;
                auto invalid = WirCppBackend{}.generate(worker);
                bool rejectedWorker = false;
                for (const auto& d : invalid.diagnostics())
                    rejectedWorker |= d.code == "WCPP1214";
                if (!expect(!invalid.succeeded() && rejectedWorker,
                            "worker application stage must require thread-transfer lowering"))
                    return 1;
                auto executable = *module;
                executable.contract.kind = wio::wir::ModuleKind::Program;
                auto code = WirCppBackend{}.generate(executable);
                if (!expect(code.succeeded() && compileGeneratedCode(code.code(), true),
                            "application standalone main must execute with real frame delta"))
                    return 1;
            }
            if (reflectionTest) {
                auto behavioral = *module;
                auto found = std::ranges::find_if(behavioral.contract.attributes,
                                                  [](const auto& a) { return bool(a.targetFunction); });
                if (found == behavioral.contract.attributes.end())
                    return 1;
                found->processors.push_back({.stableId = 123,
                                             .canonicalTypeName = "Probe",
                                             .hookName = "Before",
                                             .hookMode = "no_args",
                                             .phase = wio::wir::AttributeProcessorPhase::Pre,
                                             .valueType = behavioral.types.i32Type()});
                auto invalid = WirCppBackend{}.generate(behavioral);
                bool rejectedBehavior = false;
                for (const auto& d : invalid.diagnostics())
                    rejectedBehavior |= d.code == "WCPP1215" ||
                                        (d.code == "WCPP1000" && d.message.find("LIR1509") != std::string::npos);
                if (!expect(!invalid.succeeded() && rejectedBehavior,
                            "behavioral attribute must never be silently omitted"))
                    return 1;
            }
            auto directory =
                fs::temp_directory_path() /
                ("wio-sdk-wir-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
            fs::create_directories(directory);
            struct Cleanup {
                fs::path path;
                ~Cleanup() {
                    std::error_code e;
                    fs::remove_all(path, e);
                }
            } cleanup{directory};
            auto cpp = directory / "module.cpp";
            {
                std::ofstream stream(cpp);
                stream << generated.code();
            }
#if defined(_WIN32)
            auto dll = directory / "module.dll";
#else
            auto dll = directory / "module.so";
#endif
            auto host = directory / "host.exe";
            const auto quote = [](const auto& v) { return "\"" + std::string(v) + "\""; };
            const std::string includes = " -I" + quote(WIO_TEST_RUNTIME_INCLUDE) + " -I" +
                                         quote(std::string(WIO_TEST_SOURCE_DIR) + "/sdk/include") + " -I" +
                                         quote(std::string(WIO_TEST_SOURCE_DIR) + "/tests/native");
            const auto run = [](std::string command) {
#if defined(_WIN32)
                command = "\"" + command + "\"";
#endif
                return std::system(command.c_str());
            };
            std::string compiler = quote(WIO_TEST_CXX_COMPILER) + " -std=c++20 -pthread ";
            if (run(compiler + "-shared -fPIC " + quote(cpp.string()) + includes + " " +
                    quote(WIO_TEST_RUNTIME_LIBRARY) + " -o " + quote(dll.string())) != 0) {
                std::cerr << generated.code();
                return 1;
            }
            std::string hostCommand =
                compiler +
                quote(std::string(WIO_TEST_SOURCE_DIR) + (applicationTest  ? "/tests/wir_cpp_application_host.cpp"
                                                          : reflectionTest ? "/tests/wir_cpp_reflection_host.cpp"
                                                                           : "/tests/wir_cpp_sdk_host.cpp")) +
                includes + " -o " + quote(host.string());
#if !defined(_WIN32)
            hostCommand += " -ldl";
#endif
            if (run(hostCommand) != 0)
                return 1;
            const int hostExit = run(quote(host.string()) + " " + quote(dll.string()));
            if (hostExit != 0)
                std::cerr << "SDK host exit: " << hostExit << '\n';
            return expect(hostExit == 0, "separate C++ SDK host must load and execute the WIR DLL") ? 0 : 1;
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            return 1;
        }
    }

    if (argc == 2 && std::string(argv[1]) == "--async-only") {
        try {
            using namespace wio::wir;
            std::ifstream fixture(std::string(WIO_TEST_SOURCE_DIR) + "/tests/wir_cpp_async_run.wio");
            const std::string source{std::istreambuf_iterator<char>(fixture), std::istreambuf_iterator<char>()};
            if (!expect(!source.empty(), "async fixture should be readable"))
                return 1;
            typed::Module original;
            auto module = makeLanguageSurfaceModule(source, &original, true);
            if (!module)
                return 1;
            FunctionId recorder;
            for (const auto& function : original.functions)
                if (function.name == "RecordExecutor")
                    recorder = function.id;
            std::size_t switches = 0;
            for (auto& function : original.functions) {
                if (function.name != "ExecutorProbe")
                    continue;
                for (auto& block : function.blocks) {
                    std::vector<typed::Instruction> instructions;
                    for (const auto& instruction : block.instructions) {
                        if (instruction.callee == recorder) {
                            const AsyncExecutorKind executors[] = {AsyncExecutorKind::Worker,
                                                                   AsyncExecutorKind::Blocking, AsyncExecutorKind::Io,
                                                                   AsyncExecutorKind::Main};
                            instructions.push_back(typed::Instruction{.opcode = typed::Opcode::ExecutorSwitch,
                                                                      .asyncOperation = AsyncOperation::SwitchExecutor,
                                                                      .asyncExecutor = executors[switches++]});
                        }
                        instructions.push_back(instruction);
                    }
                    block.instructions = std::move(instructions);
                }
            }
            if (!expect(switches == 4, "all four canonical executor destinations need probes"))
                return 1;
            auto switched = LoweringPipeline{}.lower(original);
            if (!switched.succeeded()) {
                for (const auto& diagnostic : switched.diagnostics())
                    std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
                return 1;
            }
            module = switched.takeModule();
            const auto generated = WirCppBackend{}.generate(*module);
            for (const auto& diagnostic : generated.diagnostics())
                std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
            if (!generated.succeeded())
                return 1;
            bool ok = true;
            const auto repeated = LoweringPipeline{}.lower(original);
            ok &= expect(repeated.succeeded() &&
                             lowered::Printer{}.print(repeated.module()) == lowered::Printer{}.print(*module),
                         "coroutine lowering must be deterministic");
            ok &= expect(generated.code().find("co_await") != std::string::npos &&
                             generated.code().find("BlockOn(") == std::string::npos,
                         "await must suspend rather than block a worker");
            auto broken = *module;
            for (auto& function : broken.functions)
                if (function.coroutine && !function.coroutine->states.empty()) {
                    ++function.coroutine->states.front().index;
                    break;
                }
            ok &= expect(!WirCppBackend{}.generate(broken).succeeded(),
                         "corrupt coroutine state must fail before emission");
            broken = *module;
            for (auto& function : broken.functions)
                if (function.coroutine && function.coroutine->retainedReceiver) {
                    function.coroutine->retainedReceiver = {};
                    break;
                }
            ok &= expect(!WirCppBackend{}.generate(broken).succeeded(), "async receiver ownership must be verified");
            broken = *module;
            for (auto& function : broken.functions)
                if (function.coroutine && !function.coroutine->frameSlots.empty()) {
                    function.coroutine->frameSlots.front().type = broken.types.voidType();
                    break;
                }
            ok &= expect(!WirCppBackend{}.generate(broken).succeeded(),
                         "frame value types must match their SSA definitions");
            broken = *module;
            for (auto& function : broken.functions)
                if (function.coroutine && !function.coroutine->states.empty()) {
                    function.coroutine->states.front().executor = AsyncExecutorKind::Io;
                    break;
                }
            ok &= expect(!WirCppBackend{}.generate(broken).succeeded(),
                         "executor state and suspend instruction must agree");
            const auto functionId = [&](const std::string& name) {
                for (const auto& function : module->functions)
                    if (function.name == name && !function.isAbstract)
                        return "_wio_f" + std::to_string(function.id.value());
                throw std::runtime_error("missing async function " + name);
            };
            std::string counterType;
            const std::string destroyed = "asyncDestroyed.load()";
            for (std::size_t i = 0; i < module->types.size(); ++i)
                if (module->types.types()[i].name == "Counter")
                    counterType = "_wio_obj" + std::to_string(i);
            std::string harness =
                "#include <atomic>\n#include <thread>\n#include <array>\nstatic std::atomic<int> asyncDestroyed{0};\n"
                "static void RecordAsyncDestroy() { ++asyncDestroyed; }\n"
                "static std::array<std::thread::id, 4> executorThreads;\n"
                "static void RecordAsyncExecutor(int index) { executorThreads.at(index) = std::this_thread::get_id(); "
                "}\n"
                "static std::atomic<int> afterCancel{0};\nstatic void RecordCancelledBody() { ++afterCancel; }\n"
                "#define main wio_async_entry\n" +
                generated.code() +
                "\n#undef main\n"
                "struct CancelCurrent { bool await_ready() { return false; }\n"
                "  template<class P> bool await_suspend(std::coroutine_handle<P> h) { h.promise().state->Cancel(); "
                "return false; }\n"
                "  void await_resume() {} };\n"
                "wio::runtime::AsyncTask<void> CheckpointProbe() { co_await CancelCurrent{};\n"
                "  co_await wio::wir_backend::CancellationCheckpoint{}; ++afterCancel; }\n"
                "int main() {\n"
                "  using namespace wio::runtime;\n"
                "  if (int result = wio_async_entry()) return result;\n"
                "  auto baseline = std::chrono::steady_clock::now() + std::chrono::seconds(2);\n"
                "  while (asyncDestroyed != 1 && std::chrono::steady_clock::now() < baseline) "
                "std::this_thread::yield();\n"
                "  if (asyncDestroyed != 1) return 25; asyncDestroyed = 0;\n"
                "  auto checkpoint = CheckpointProbe(); if (!checkpoint.IsReady() || !checkpoint.IsCancelled() || "
                "afterCancel != 0) return 26;\n"
                "  auto mainWait = " +
                functionId("MainWait") +
                "();\n"
                "  auto mainDeadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);\n"
                "  while (AsyncMainPendingCount() == 0 && std::chrono::steady_clock::now() < mainDeadline) "
                "mainWait.WaitFor(1);\n"
                "  if (AsyncMainPendingCount() == 0) { std::cerr << \"main handoff missing: ready=\" << "
                "mainWait.IsReady() << \" cancelled=\" << mainWait.IsCancelled() << \" faulted=\" << "
                "mainWait.IsFaulted() << \" worker-pending=\" << DefaultAsyncScheduler().PendingCount() "
                "<< '\\n'; return 27; } mainWait.Cancel();\n"
                "  if (!mainWait.WaitFor(2000) || !mainWait.IsCancelled()) return 28;\n"
                "  DrainAsyncMainExecutor(); if (afterCancel != 0) return 29;\n"
                "  auto ready = " +
                functionId("Immediate") +
                "(37); ready.Cancel(); if (ready.Get() != 37) return 24;\n"
                "  wio::wir_backend::RunEntry(" +
                functionId("ExecutorProbe") +
                "());\n"
                "  if (executorThreads[3] != std::this_thread::get_id()) return 20;\n"
                "  for (int i = 0; i < 3; ++i) for (int j = i + 1; j < 4; ++j) if (executorThreads[i] == "
                "executorThreads[j]) return 21;\n"
                "  auto pending = " +
                functionId("Parent") +
                "();\n"
                "  if (pending.IsReady()) return 10; pending.Cancel();\n"
                "  if (!pending.WaitFor(2000)) return 11;\n"
                "  bool cancelled = false; try { pending.Get(); } catch (const AsyncCancelled&) { cancelled = true; }\n"
                "  if (!cancelled) return 12;\n"
                "  auto failure = " +
                functionId("Fail") +
                "();\n"
                "  if (!failure.WaitFor(2000) || !failure.IsFaulted()) return 13;\n"
                "  bool failed = false; try { failure.Get(); } catch (const std::exception&) { failed = true; }\n"
                "  if (!failed || asyncDestroyed != 1) return 14;\n"
                "  using C = " +
                counterType +
                ";\n"
                "  auto counter = Ref<C>::Create(wio::wir_backend::SkipConstructor{}); counter->_f0 = 42;\n"
                "  auto read = " +
                functionId("Read") +
                "(wio::wir_backend::Place<Ref<C>>::borrow(counter));\n"
                "  if (counter->StrongCount() != 2) return 15; counter.Reset();\n"
                "  if (!read.WaitFor(2000) || read.Get() != 42) return 16;\n"
                "  auto until = std::chrono::steady_clock::now() + std::chrono::seconds(2);\n"
                "  while (" +
                destroyed +
                " != 2 && std::chrono::steady_clock::now() < until) std::this_thread::yield();\n"
                "  if (" +
                destroyed +
                " != 2) return 17;\n"
                "  { auto result = " +
                functionId("OwningResult") +
                "(); if (!result.WaitFor(2000)) return 22;\n"
                "    auto first = result.Get(); auto second = result.Get(); if (first.Get() != second.Get() || "
                "first->_f0 != 73) return 23; }\n"
                "  auto waitingObject = Ref<C>::Create(wio::wir_backend::SkipConstructor{});\n"
                "  auto methodWait = " +
                functionId("Wait") +
                "(wio::wir_backend::Place<Ref<C>>::borrow(waitingObject));\n"
                "  waitingObject.Reset(); methodWait.Cancel(); if (!methodWait.WaitFor(2000) || "
                "!methodWait.IsCancelled()) return 31;\n"
                "  auto owned = " +
                functionId("OwnAcrossWait") +
                "(); owned.Cancel();\n"
                "  if (!owned.WaitFor(2000)) return 18;\n"
                "  ShutdownAsyncRuntime();\n"
                "  if (" +
                destroyed +
                " != 5) return 19;\n"
                "  auto stopped = " +
                functionId("ExecutorProbe") +
                "();\n"
                "  if (!stopped.WaitFor(2000) || !stopped.IsFaulted()) return 30;\n"
                "  return 0;\n}\n";
            ok &= expect(compileGeneratedCode(harness, true),
                         "async source, cancellation, fault and lifetime probes must execute");
            return ok ? 0 : 1;
        } catch (const std::exception& error) {
            std::cerr << "Async fixture failed: " << error.what() << '\n';
            return 1;
        }
    }

    if (argc == 2 && std::string(argv[1]) == "--objects-only")
    {
        std::ifstream fixture(std::string(WIO_TEST_SOURCE_DIR) + "/tests/wir_cpp_objects_run.wio");
        const std::string source{std::istreambuf_iterator<char>(fixture), std::istreambuf_iterator<char>()};
        if (!expect(!source.empty(), "object fixture should be readable")) return 1;
        wio::wir::typed::Module original;
        const auto module = makeLanguageSurfaceModule(source, &original);
        if (!expect(module.has_value(), "object fixture must lower")) return 1;
        const auto generated = WirCppBackend{}.generate(*module);
        for (const auto& diagnostic : generated.diagnostics()) std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        if (!generated.succeeded()) { std::cerr << wio::wir::lowered::Printer{}.print(*module); return 1; }
        bool ok = true;
        const auto repeated = wio::wir::LoweringPipeline{}.lower(original);
        ok &= expect(repeated.succeeded() && wio::wir::lowered::Printer{}.print(repeated.module()) ==
            wio::wir::lowered::Printer{}.print(*module), "generic hierarchy lowering must be deterministic");
        auto broken = *module;
        bool damaged = false;
        for (std::size_t i = 0; i < broken.types.size(); ++i)
        {
            auto& type = broken.types.getMutable(wio::wir::TypeId{static_cast<std::uint32_t>(i)});
            if (type.name == "Derived" && !type.dispatchEntries.empty())
            { ++type.dispatchEntries.front().slot; damaged = true; break; }
        }
        ok &= expect(damaged && !wio::wir::lowered::Verifier{}.verify(broken).succeeded(), "invalid dispatch contracts must fail verification");
        ok &= expect(!WirCppBackend{}.generate(broken).succeeded(), "invalid dispatch must fail closed before emission");
        broken = *module;
        for (auto& function : broken.functions)
            for (auto& block : function.blocks)
                for (auto& instruction : block.instructions)
                    if (instruction.opcode == wio::wir::lowered::Opcode::FieldPlace) ++instruction.projectionIndex;
        ok &= expect(!wio::wir::lowered::Verifier{}.verify(broken).succeeded(), "invalid declaring-subobject field indices must fail verification");
        broken = *module;
        for (auto& function : broken.functions)
            for (auto& block : function.blocks)
                for (auto& instruction : block.instructions)
                    if (instruction.opcode == wio::wir::lowered::Opcode::ConstructObject)
                        instruction.callee = wio::wir::FunctionId{999999};
        ok &= expect(!WirCppBackend{}.generate(broken).succeeded(), "unknown constructor body must fail before emission");
        broken = *module;
        for (std::size_t i = 0; i < broken.types.size(); ++i)
        {
            const wio::wir::TypeId id{static_cast<std::uint32_t>(i)};
            if (broken.types.get(id).name == "Base") { broken.types.getMutable(id).baseTypes.push_back(id); break; }
        }
        ok &= expect(!wio::wir::lowerHierarchy(broken).empty(), "cyclic hierarchy must fail bounded lowering");
        const auto typeId = [&](const std::string& name)
        {
            for (std::size_t i = 0; i < module->types.size(); ++i) if (module->types.types()[i].name == name) return std::to_string(i);
            throw std::runtime_error("missing test type " + name);
        };
        const auto functionId = [&](const std::string& name)
        {
            for (const auto& function : module->functions) if (function.name == name) return std::to_string(function.id.value());
            throw std::runtime_error("missing test function " + name);
        };
        std::string orderGlobal;
        for (const auto& global : module->globals) if (global.name == "destructionOrder") orderGlobal = "_wio_g" + std::to_string(global.id.value());
        std::string harness = "#define main wio_object_entry\n" + generated.code() + "\n#undef main\nint main() {\n"
            "  if (int result = wio_object_entry()) return result;\n"
            "  bool rejected = false; try { (void)_wio_f" + functionId("InvalidFit") + "(); } catch (const std::runtime_error&) { rejected = true; }\n"
            "  if (!rejected) return 91;\n"
            "  using D = _wio_obj" + typeId("Derived") + "; using I = _wio_obj" + typeId("IRead") + ";\n"
            "  if (wio::wir_backend::object_cast<I>(wio::runtime::Ref<D>{})) return 90;\n"
            "  auto object = wio::runtime::Ref<D>::Create();\n"
            "  auto borrow = wio::wir_backend::Place<wio::runtime::Ref<D>>::borrow(object);\n"
            "  if (object->StrongCount() != 1) return 92;\n"
            "  wio::runtime::Ref<I> alias(wio::wir_backend::object_cast<I>(borrow));\n"
            "  if (object->StrongCount() != 2 || wio::wir_backend::object_identity(object) != wio::wir_backend::object_identity(alias)) return 93;\n"
            "  using L = _wio_obj" + typeId("Life") + "; " + orderGlobal + " = 0;\n"
            "  auto life = wio::runtime::Ref<L>::Create(); wio::runtime::WeakRef<L> weak(life); life.Reset();\n"
            "  if (weak.Lock() || " + orderGlobal + " != 0) return 94;\n"
            "  weak.Reset(); if (" + orderGlobal + " != 21) return 95;\n"
            "  return 0;\n}\n";
        ok &= expect(compileGeneratedCode(harness, true), "object/interface source and lifetime/cast boundary probes must execute");
        return ok ? 0 : 1;
    }

    if (argc == 2 && std::string(argv[1]) == "--generics-only")
    {
        std::ifstream fixture(std::string(WIO_TEST_SOURCE_DIR) + "/tests/wir_cpp_generics_run.wio");
        const std::string source{std::istreambuf_iterator<char>(fixture), std::istreambuf_iterator<char>()};
        if (!expect(!source.empty(), "generic fixture should be readable")) return 1;
        wio::wir::typed::Module original;
        const auto module = makeLanguageSurfaceModule(source, &original);
        if (!expect(module.has_value(), "generic source must materialize and lower")) return 1;
        bool ok = true;
        auto specialized = original;
        ok &= expect(wio::wir::GenericSpecializer{}.specialize(specialized).empty(), "materialization should succeed");
        const auto snapshot = wio::wir::typed::Printer{}.print(specialized);
        ok &= expect(wio::wir::GenericSpecializer{}.specialize(specialized).empty() &&
            snapshot == wio::wir::typed::Printer{}.print(specialized), "materialization must be idempotent");
        auto repeated = original;
        ok &= expect(wio::wir::GenericSpecializer{}.specialize(repeated).empty() &&
            snapshot == wio::wir::typed::Printer{}.print(repeated), "specialization identities must be deterministic");
        const auto count = [&](const std::string& prefix)
        {
            return std::ranges::count_if(module->functions, [&](const auto& function)
                { return function.name.starts_with(prefix + "$specialized."); });
        };
        ok &= expect(count("Identity") == 3 && count("Repeat") == 2 && count("FixedHead") == 1 &&
            count("MutualA") == 1 && count("MutualB") == 1,
            "duplicate calls, recursion, and inferred/explicit const arguments must share concrete bodies");
        auto limited = original;
        const auto limit = wio::wir::GenericSpecializer{1}.specialize(limited);
        ok &= expect(std::ranges::any_of(limit, [](const auto& d) { return d.code == "WIR3101"; }),
            "expansion limits must fail with a stable diagnostic");
        auto invalid = original;
        bool changed = false;
        for (auto& function : invalid.functions)
            if (function.name == "Entry")
                for (auto& block : function.blocks)
                    for (auto& instruction : block.instructions)
                        if (!changed && !instruction.genericArguments.empty())
                        { instruction.genericArguments.front() = invalid.types.stringType(); changed = true; }
        const auto rejected = wio::wir::GenericSpecializer{}.specialize(invalid);
        ok &= expect(changed && std::ranges::any_of(rejected, [](const auto& d) { return d.code == "WIR3100"; }),
            "conflicting pinned generic arguments must not produce an incorrect specialization");
        // A concrete function-reference signature is already a WIR contract;
        // exercise it independently of contextual generic-reference source syntax.
        auto references = original;
        using namespace wio::wir;
        const TypeId callable = references.types.intern(Type{.kind = TypeKind::Function,
            .arguments = {references.types.i32Type(), references.types.i32Type()},
            .ownership = OwnershipModel::ReferenceCounted, .cleanup = CleanupKind::ReleaseReference});
        typed::Function probe;
        probe.id = FunctionId{std::ranges::max(references.functions, {}, [](const auto& f) { return f.id.value(); }).id.value() + 1};
        probe.name = "GenericReferenceProbe";
        probe.returnType = references.types.i32Type();
        probe.callableType = references.types.intern(Type{.kind = TypeKind::Function,
            .arguments = {probe.returnType}, .ownership = OwnershipModel::ReferenceCounted, .cleanup = CleanupKind::ReleaseReference});
        const auto identity = std::ranges::find(references.functions, std::string("Identity"), &typed::Function::name);
        typed::BasicBlock body;
        body.id = BlockId{0};
        body.name = "entry";
        body.instructions = {
            typed::Instruction{.opcode = typed::Opcode::FunctionReference, .result = ValueId{0}, .resultType = callable,
                .callee = identity->id, .specializationKey = "reference-probe", .resultOwnership = typed::ValueOwnership::Owned},
            typed::Instruction{.opcode = typed::Opcode::Constant, .result = ValueId{1}, .resultType = probe.returnType,
                .literal = std::int64_t{42}},
            typed::Instruction{.opcode = typed::Opcode::IndirectCall, .result = ValueId{2}, .resultType = probe.returnType,
                .operands = {ValueId{0}, ValueId{1}}, .signatureTypes = {callable, probe.returnType}},
            typed::Instruction{.opcode = typed::Opcode::Release, .operands = {ValueId{0}}},
            typed::Instruction{.opcode = typed::Opcode::Return, .operands = {ValueId{2}}}
        };
        probe.blocks.push_back(std::move(body));
        const FunctionId probeId = probe.id;
        references.functions.push_back(std::move(probe));
        const auto referenceModule = LoweringPipeline{}.lower(references);
        for (const auto& diagnostic : referenceModule.diagnostics()) std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        if (!expect(referenceModule.succeeded(), "generic function-reference probe must lower")) return 1;
        const auto code = WirCppBackend{}.generate(referenceModule.module());
        for (const auto& diagnostic : code.diagnostics())
            std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        if (!expect(code.succeeded(), "specialized generic bodies must emit C++")) return 1;
        const std::string harness = "#define main wio_fixture_main\n" + code.code() +
            "\n#undef main\nint main() { int result = wio_fixture_main(); if (result) return result; return _wio_f" +
            std::to_string(probeId.value()) + "() == 42 ? 0 : 91; }\n";
        ok &= expect(compileGeneratedCode(harness, true), "generic program and function-reference probe must execute successfully");
        return ok ? 0 : 1;
    }

    const auto generated = WirCppBackend{}.generate(makeExecutableModule());
    bool ok = true;
    ok &= expect(generated.succeeded(), "valid scalar Lowered WIR should generate C++");
    ok &= expect(generated.code().find("_wio_f0") != std::string::npos,
        "generated code should use stable WIR function identities");
    ok &= expect(generated.code().find("switch (_block)") == std::string::npos,
        "single-block functions should bypass the CFG state machine");
    ok &= expect(generated.code().find("int main()") != std::string::npos,
        "program modules should receive an entry adapter");
    ok &= expect(compileGeneratedCode(generated.code()),
        "generated WIR C++ should compile with the configured host compiler");

    const auto languageModule = makeLanguageSurfaceModule();
    ok &= expect(languageModule.has_value(),
        "enum/flagset and Option/Result source should lower to canonical WIR");
    if (languageModule)
    {
        const auto languageGenerated = WirCppBackend{}.generate(*languageModule);
        if (!languageGenerated.succeeded())
            for (const auto& diagnostic : languageGenerated.diagnostics())
                std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        ok &= expect(languageGenerated.succeeded(),
            "enum/flagset and Option/Result WIR should generate C++");
        ok &= expect(languageGenerated.code().find("_wio_enum_name") != std::string::npos,
            "enum reflection helpers should be emitted from canonical layout metadata");
        ok &= expect(languageGenerated.code().find("Result<T> does not contain a success value") != std::string::npos,
            "Result unwrap should preserve its checked failure boundary");
        ok &= expect(languageGenerated.code().find("goto _b") != std::string::npos &&
                         languageGenerated.code().find("switch (_block)") == std::string::npos,
            "synchronous multi-block functions should use direct canonical CFG edges");
        const std::string harness = "#define main wio_fixture_main\n" + languageGenerated.code() +
            "\n#undef main\nint main() { return wio_fixture_main() == 13 ? 0 : 1; }\n";
        ok &= expect(compileGeneratedCode(harness, true),
            "direct CFG must execute enum/Option/Result branches and propagation with the expected result");
    }

    const auto unsupported = WirCppBackend{}.generate(makeUnsupportedModule());
    if (unsupported.succeeded() || !std::ranges::any_of(unsupported.diagnostics(), [](const auto& diagnostic)
        { return diagnostic.code == "WCPP1205"; }))
        for (const auto& diagnostic : unsupported.diagnostics())
            std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
    ok &= expect(!unsupported.succeeded(), "unsupported WIR operations should fail before C++ emission");
    ok &= expect(std::ranges::any_of(unsupported.diagnostics(), [](const auto& diagnostic)
        { return diagnostic.code == "WCPP1205"; }),
        "unsupported operation should have a stable backend diagnostic code");
    ok &= expect(unsupported.code().empty(), "failed generation should not expose partial C++ output");
    std::ifstream fixture(std::string(WIO_TEST_SOURCE_DIR) + "/tests/wir_cpp_containers_run.wio");
    const std::string source{std::istreambuf_iterator<char>(fixture), std::istreambuf_iterator<char>()};
    ok &= expect(!source.empty(), "container runtime fixture should be readable");
    const auto containers = makeLanguageSurfaceModule(source);
    ok &= expect(containers.has_value(), "container and iterator source should lower");
    if (containers)
    {
        auto malformed = *containers;
        bool changed = false;
        for (auto& function : malformed.functions)
            for (auto& block : function.blocks)
                for (auto& instruction : block.instructions)
                    if (!changed && instruction.opcode == wio::wir::lowered::Opcode::IteratorValue)
                    {
                        instruction.selector = "nonexistent_field";
                        changed = true;
                    }
        const auto rejected = WirCppBackend{}.generate(malformed);
        ok &= expect(changed && !rejected.succeeded() && rejected.code().empty() &&
            std::ranges::any_of(rejected.diagnostics(), [](const auto& diagnostic)
                { return diagnostic.code == "WCPP1210"; }),
            "malformed iterator projection must fail with a backend diagnostic");
        const auto code = WirCppBackend{}.generate(*containers);
        for (const auto& diagnostic : code.diagnostics())
            std::cerr << diagnostic.code << ": " << diagnostic.message << '\n';
        ok &= expect(code.succeeded(), "container and iterator module should emit C++");
        if (code.succeeded())
        {
            const std::string harness = "#define main wio_fixture_main\n" + code.code() + R"CPP(
#undef main
int main() {
    using wio::wir_backend::Iterator;
    int rejected = 0;
    std::vector<int> values{1, 2};
    try { Iterator<int>::range(0, 2, 0, false); }
    catch (const wio::runtime::RuntimeException&) { ++rejected; }
    try { Iterator<std::vector<int>>::container(values, -1); }
    catch (const wio::runtime::RuntimeException&) { ++rejected; }
    try { Iterator<std::vector<int>>::container(values, 0); }
    catch (const wio::runtime::RuntimeException&) { ++rejected; }
    auto minimum = Iterator<int>::range(std::numeric_limits<int>::min() + 1,
        std::numeric_limits<int>::min(), -1, true);
    int count = 0;
    while (minimum.hasNext()) { ++count; minimum.advance(); if (count > 2) return 91; }
    if (rejected != 3 || count != 2) return 92;
    return wio_fixture_main();
}
)CPP";
            ok &= expect(compileGeneratedCode(harness, true), "container/Unicode/iterator program and boundary checks must execute successfully");
        }
    }
    return ok ? 0 : 1;
}
