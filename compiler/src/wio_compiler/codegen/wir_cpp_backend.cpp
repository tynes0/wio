#include "wio/codegen/wir_cpp_backend.h"
#include "wio/codegen/wir_cpp_receiver_plan.h"
#include "wio/codegen/wir_cpp_storage_plan.h"
#include "wio/codegen/wir_cpp_scalar_format_plan.h"
#include "wio/codegen/wir_cpp_string_transfer_plan.h"
#include "wio/codegen/wir_cpp_string_init_plan.h"
#include "wio/codegen/wir_intrinsics.h"
#include "wio/codegen/wir_module_emitter.h"
#include "wio/codegen/wir_native_bridge_plan.h"
#include "wio/codegen/wir_native_object_emitter.h"
#include "wio/codegen/wir_reflection_emitter.h"

#include "wio/common/profiling.h"
#include "wio/wir/lowered_ir_verifier.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cctype>
#include <concepts>
#include <iomanip>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace wio::codegen
{
    struct WirCppResultSink final
    {
        static void setCode(WirCppGenerationResult& result, std::string code)
        {
            result.code_ = std::move(code);
        }

        static void addDiagnostic(WirCppGenerationResult& result, WirCppDiagnostic diagnostic)
        {
            result.diagnostics_.push_back(std::move(diagnostic));
        }
    };

    namespace
    {
        using namespace wir;
        namespace lowered = wir::lowered;

        std::string cppString(const std::string_view value)
        {
            constexpr char hex[] = "0123456789abcdef";
            std::string output;
            output.reserve(value.size() + 2);
            output.push_back('"');
            for (const unsigned char character : value)
            {
                switch (character)
                {
                case '\\':
                    output += "\\\\";
                    break;
                case '\0':
                    output += "\\000";
                    break;
                case '"':
                    output += "\\\"";
                    break;
                case '\n':
                    output += "\\n";
                    break;
                case '\r':
                    output += "\\r";
                    break;
                case '\t':
                    output += "\\t";
                    break;
                default:
                    if (character < 0x20)
                    {
                        output += "\\x";
                        output.push_back(hex[character >> 4]);
                        output.push_back(hex[character & 0x0f]);
                    }
                    else
                        output.push_back(static_cast<char>(character));
                    break;
                }
            }
            output.push_back('"');
            return output;
        }

        std::string safeIdentifier(const std::string_view value)
        {
            std::string result;
            result.reserve(value.size() + 1);
            for (const unsigned char character : value)
                result += std::isalnum(character) || character == '_' ? static_cast<char>(character) : '_';
            if (result.empty() || std::isdigit(static_cast<unsigned char>(result.front())))
                result.insert(result.begin(), '_');
            return result;
        }

        std::string typeName(const TypeId id)
        {
            return "_wio_t" + std::to_string(id.value());
        }
        std::string objectName(const TypeId id)
        {
            return "_wio_obj" + std::to_string(id.value());
        }
        std::string functionName(const FunctionId id)
        {
            return "_wio_f" + std::to_string(id.value());
        }
        std::string coreFunctionName(const FunctionId id)
        {
            return "_wio_core_f" + std::to_string(id.value());
        }
        std::string globalName(const GlobalId id)
        {
            return "_wio_g" + std::to_string(id.value());
        }
        std::string valueName(const ValueId id)
        {
            return "_v" + std::to_string(id.value());
        }

        class CppOutputBuffer final
        {
        public:
            void reserve(const std::size_t capacity)
            {
                value_.reserve(capacity);
            }

            CppOutputBuffer& operator<<(const std::string_view value)
            {
                value_.append(value);
                return *this;
            }

            CppOutputBuffer& operator<<(const std::string& value)
            {
                value_.append(value);
                return *this;
            }

            CppOutputBuffer& operator<<(const char* value)
            {
                value_.append(value);
                return *this;
            }

            CppOutputBuffer& operator<<(const char value)
            {
                value_.push_back(value);
                return *this;
            }

            CppOutputBuffer& operator<<(const bool value)
            {
                value_.push_back(value ? '1' : '0');
                return *this;
            }

            template <std::integral Integer>
                requires(!std::same_as<Integer, char> && !std::same_as<Integer, bool>)
            CppOutputBuffer& operator<<(const Integer value)
            {
                char buffer[32];
                const auto [end, error] = std::to_chars(buffer, buffer + sizeof(buffer), value);
                if (error == std::errc{})
                    value_.append(buffer, end);
                return *this;
            }

            [[nodiscard]] std::string take()
            {
                return std::move(value_);
            }

        private:
            std::string value_;
        };

        class Emitter final
        {
        public:
            Emitter(const lowered::Module& module, WirCppGenerationResult& result, const WirCppBackendOptions& options,
                    const std::span<const TypeId> dynamicPayloadTypes = {})
                : module_(module), result_(result), options_(options), dynamicPayloadTypes_(dynamicPayloadTypes)
            {
                functions_.reserve(module.functions.size());
                for (const lowered::Function& function : module.functions)
                    functions_.emplace(function.id.value(), &function);
                globals_.reserve(module.globals.size());
                for (const lowered::Global& global : module.globals)
                    globals_.emplace(global.id.value(), &global);

                std::size_t estimatedOutputSize =
                    16 * 1024 + module.types.size() * 256 + module.functions.size() * 512 + module.globals.size() * 64;
                for (const lowered::Function& function : module.functions)
                    for (const lowered::BasicBlock& block : function.blocks)
                        estimatedOutputSize += block.parameters.size() * 64 + block.instructions.size() * 256;
                output_.reserve(estimatedOutputSize);

                openTypeCache_.assign(module.types.size(), 0);
                cppTypeCache_.resize(module.types.size());
                cppTypeCacheReady_.assign(module.types.size(), false);

                std::unordered_map<std::uint32_t, std::vector<const AttributeApplicationDescriptor*>> attributes;
                attributes.reserve(module.contract.attributes.size());
                for (const auto& attribute : module.contract.attributes)
                    if (attribute.targetFunction)
                        attributes[attribute.targetFunction.value()].push_back(&attribute);
                behavioralPipelines_.reserve(attributes.size());
                for (auto& [function, applications] : attributes)
                {
                    std::ranges::stable_sort(applications, {}, &AttributeApplicationDescriptor::sourceOrder);
                    auto& pipeline = behavioralPipelines_[function];
                    for (const auto* application : applications)
                        for (const auto& processor : application->processors)
                            if (processor.phase == AttributeProcessorPhase::Pre ||
                                processor.phase == AttributeProcessorPhase::Post ||
                                processor.phase == AttributeProcessorPhase::Finally ||
                                processor.phase == AttributeProcessorPhase::Around)
                                pipeline.push_back(&processor);
                }
            }

            void run()
            {
                if (options_.verifyInput)
                {
                    common::profiling::Scope verifyScope("Backend.Cpp.VerifyInput");
                    const lowered::VerificationResult verification = lowered::Verifier{}.verify(module_);
                    verifyScope.stop();
                    for (const lowered::VerificationDiagnostic& diagnostic : verification.diagnostics())
                    {
                        diagnose("WCPP1000", "invalid Lowered WIR: " + diagnostic.code + ": " + diagnostic.message,
                                 diagnostic.source, diagnostic.function, diagnostic.block);
                    }
                    if (!verification.succeeded())
                        return;
                }

                {
                    common::profiling::Scope scope("Backend.Cpp.ValidateTypes");
                    validateTypes();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.ValidateInstructions");
                    validateInstructions();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.ValidateWireBoundaries");
                    validateWireBoundaries();
                }
                if (!result_.succeeded())
                    return;

                {
                    common::profiling::Scope scope("Backend.Cpp.EmitPreamble");
                    emitPreamble();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitNominals");
                    nativeProxyTypes_ = WirNativeObjectEmitter::eligibleTypes(module_, dynamicPayloadTypes_);
                    nativeProxyHierarchyTypes_ =
                        WirNativeObjectEmitter::hostedHierarchyTypes(module_, nativeProxyTypes_);
                    emitNominalDeclarations();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitStructuralAliases");
                    emitStructuralAliases();
                }
                cppTypeCacheEnabled_ = true;
                {
                    common::profiling::Scope scope("Backend.Cpp.PlanReceivers");
                    for (const auto& function : module_.functions)
                    {
                        if (functionIsOpen(function) || !behavioralPipeline(function.id).empty() ||
                            nativeProxyHierarchyTypes_.contains(function.ownerType))
                            continue;
                        auto plan = WirCppReceiverPlan::build(module_, function);
                        if (plan.eligible())
                            receiverPlans_.emplace(function.id.value(), std::move(plan));
                    }
                }
                output_ << WirNativeObjectEmitter::emitCodecs(module_, nativeProxyTypes_,
                                                              [this](TypeId id) { return cppType(id); });
                output_ << WirModuleEmitter::emitCallableCodecs(
                    module_, [this](TypeId id) { return cppType(id); }, dynamicPayloadTypes_);
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitReflection");
                    output_ << WirReflectionEmitter::traits(module_, [this](TypeId id) { return cppType(id); });
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitFunctionDeclarations");
                    emitFunctionDeclarations();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitHierarchy");
                    emitHierarchyBodies();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitGlobals");
                    emitGlobals();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitFunctions");
                    emitFunctions();
                }
                emitGlobalLifecycle();
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitModule");
                    output_ << WirModuleEmitter::emit(
                        module_, [this](TypeId id) { return cppType(id); }, options_.emitNativeTaskSidecars,
                        dynamicPayloadTypes_, options_.deferModuleGlobals && !module_.globals.empty());
                    output_ << WirNativeObjectEmitter::emit(
                        module_, nativeProxyTypes_, [this](TypeId id) { return cppType(id); },
                        [this](const MethodLayout& method, const lowered::Function& implementation)
                        { return legacyMethodName(method, implementation); });
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.EmitMain");
                    emitMain();
                }
                {
                    common::profiling::Scope scope("Backend.Cpp.FinalizeOutput");
                    WirCppResultSink::setCode(result_, output_.take());
                }
            }

        private:
            const lowered::Module& module_;
            WirCppGenerationResult& result_;
            const WirCppBackendOptions& options_;
            std::span<const TypeId> dynamicPayloadTypes_;
            CppOutputBuffer output_;
            std::unordered_map<std::uint32_t, const lowered::Function*> functions_;
            std::unordered_map<std::uint32_t, const lowered::Global*> globals_;
            std::unordered_map<std::uint32_t, std::vector<const AttributeProcessorDescriptor*>> behavioralPipelines_;
            const lowered::Function* currentFunction_ = nullptr;
            const lowered::BasicBlock* currentBlock_ = nullptr;
            std::unordered_map<std::uint32_t, TypeId> valueTypes_;
            std::unordered_set<std::uint32_t> borrowedLoads_;
            std::unordered_set<std::uint32_t> objectBorrowedLoads_;
            std::unordered_set<std::uint32_t> ownedValues_;
            std::unordered_map<std::uint32_t, ValueId> valueAliases_;
            std::unordered_set<const lowered::Instruction*> suppressedInstructions_;
            std::unordered_set<std::uint32_t> directValues_;
            WirCppStoragePlan storagePlan_;
            WirCppStringTransferPlan stringTransferPlan_;
            WirCppStringInitPlan stringInitPlan_;
            WirCppScalarFormatPlan scalarFormatPlan_;
            std::unordered_map<std::uint32_t, WirCppReceiverPlan> receiverPlans_;
            const WirCppReceiverPlan* currentReceiverPlan_ = nullptr;
            std::unordered_set<std::uint32_t> structuralAliases_;
            std::set<TypeId> nativeProxyTypes_;
            std::set<TypeId> nativeProxyHierarchyTypes_;
            mutable std::vector<std::uint8_t> openTypeCache_;
            mutable std::vector<std::string> cppTypeCache_;
            mutable std::vector<std::uint8_t> cppTypeCacheReady_;
            std::string lastSourceFile_;
            bool cppTypeCacheEnabled_ = false;
            bool currentFunctionIsLinear_ = false;

            const std::vector<const AttributeProcessorDescriptor*>& behavioralPipeline(const FunctionId function) const
            {
                static const std::vector<const AttributeProcessorDescriptor*> empty;
                const auto found = behavioralPipelines_.find(function.value());
                return found == behavioralPipelines_.end() ? empty : found->second;
            }

            void diagnose(std::string code, std::string message, const SourceSpan& source = {},
                          const FunctionId function = {}, const BlockId block = {})
            {
                WirCppResultSink::addDiagnostic(result_, WirCppDiagnostic{.code = std::move(code),
                                                                          .message = std::move(message),
                                                                          .source = source,
                                                                          .function = function,
                                                                          .block = block});
            }

            struct OpenTypeResult
            {
                bool open = false;
                bool encounteredCycle = false;
            };

            OpenTypeResult typeIsOpenCached(const TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type)
                    return {.open = true};
                std::uint8_t& state = openTypeCache_[id.value()];
                if (state == 3)
                    return {.open = true};
                if (state == 2)
                    return {};
                if (state == 1)
                    return {.encounteredCycle = true};
                state = 1;
                if (type->kind == TypeKind::GenericParameter || type->kind == TypeKind::ConstGenericParameter ||
                    type->kind == TypeKind::GenericParameterPack || type->kind == TypeKind::ValuePack ||
                    type->kind == TypeKind::TypePack)
                {
                    state = 3;
                    return {.open = true};
                }

                bool encounteredCycle = false;
                const auto observe = [&](const TypeId nested)
                {
                    if (!nested)
                        return false;
                    const OpenTypeResult result = typeIsOpenCached(nested);
                    encounteredCycle |= result.encounteredCycle;
                    return result.open;
                };
                const bool open =
                    observe(type->extentParameter) || std::ranges::any_of(type->arguments, observe) ||
                    std::ranges::any_of(type->baseTypes, observe) ||
                    std::ranges::any_of(type->fields, [&](const FieldLayout& field) { return observe(field.type); });
                state = open ? 3 : encounteredCycle ? 0 : 2;
                return {.open = open, .encounteredCycle = encounteredCycle};
            }

            bool typeIsOpen(const TypeId id) const
            {
                return typeIsOpenCached(id).open;
            }

            bool functionIsOpen(const lowered::Function& function) const
            {
                if (!function.genericParameters.empty() || typeIsOpen(function.returnType) ||
                    (function.ownerType && typeIsOpen(function.ownerType)))
                    return true;
                return std::ranges::any_of(function.parameters, [&](const lowered::Parameter& parameter)
                                           { return typeIsOpen(parameter.type); });
            }

            bool isSyntheticRootObject(const TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                return type && type->kind == TypeKind::Named &&
                       type->nominalRepresentation == NominalRepresentation::Wio &&
                       type->nominalKind == NominalKind::Object && type->name == "object" && type->baseTypes.empty() &&
                       type->fields.empty();
            }

            void validateTypes()
            {
                for (std::size_t index = 0; index < module_.types.size(); ++index)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    const Type& type = module_.types.types()[index];
                    // Open declarations remain useful canonical metadata, but this
                    // backend emits only already-specialized concrete layouts.
                    if (typeIsOpen(id))
                        continue;
                    switch (type.kind)
                    {
                    case TypeKind::Invalid:
                    case TypeKind::GenericParameter:
                    case TypeKind::ConstGenericParameter:
                    case TypeKind::GenericParameterPack:
                    case TypeKind::ValuePack:
                    case TypeKind::TypePack:
                        diagnose("WCPP1100",
                                 "unresolved type reached the C++ backend: " + std::string(typeKindName(type.kind)));
                        break;
                    case TypeKind::ConstValue:
                        if (type.name.empty() && (type.arguments.size() != 1 ||
                                                  (module_.types.get(type.arguments.front()).kind != TypeKind::String &&
                                                   module_.types.get(type.arguments.front()).kind != TypeKind::Text)))
                            diagnose("WCPP1101", "const-value type has no canonical value");
                        break;
                    case TypeKind::Reference:
                    case TypeKind::Nullable:
                    case TypeKind::Array:
                    case TypeKind::AsyncTask:
                    case TypeKind::Iterator:
                        if (type.arguments.size() != 1)
                            diagnose("WCPP1102", "type " + std::to_string(index) + " requires one argument");
                        break;
                    case TypeKind::Dictionary:
                        if (type.arguments.size() != 2)
                            diagnose("WCPP1103", "dictionary type requires key and value arguments");
                        break;
                    case TypeKind::Function:
                        if (type.arguments.empty())
                            diagnose("WCPP1104", "function type requires a return type");
                        break;
                    case TypeKind::Named:
                        if (type.nominalKind == NominalKind::Object || type.nominalKind == NominalKind::Interface)
                        {
                            if (type.castTypes.empty())
                                diagnose("WCPP1106", "object/interface requires canonical hierarchy lowering");
                            for (const auto& entry : type.dispatchEntries)
                            {
                                if (!entry.implementation)
                                    continue;
                                const auto function = functions_.find(entry.implementation.value());
                                bool valid = function != functions_.end() && !functionIsOpen(*function->second) &&
                                             !function->second->isAbstract && function->second->isMethod &&
                                             !function->second->parameters.empty() &&
                                             std::ranges::find(type.castTypes, function->second->ownerType) !=
                                                 type.castTypes.end();
                                if (!valid)
                                {
                                    std::string detail = "dispatch requires a concrete canonical implementation with a "
                                                         "matching signature: " +
                                                         type.name + " type " + std::to_string(id.value()) + " slot " +
                                                         std::to_string(entry.slot);
                                    if (function == functions_.end())
                                        detail += " has no implementation";
                                    else
                                        detail +=
                                            " -> " + function->second->name +
                                            " (open=" + (functionIsOpen(*function->second) ? "true" : "false") +
                                            ", abstract=" + (function->second->isAbstract ? "true" : "false") +
                                            ", method=" + (function->second->isMethod ? "true" : "false") +
                                            ", parameters=" + std::to_string(function->second->parameters.size()) +
                                            ", owner=" + std::to_string(function->second->ownerType.value()) + ")";
                                    diagnose("WCPP1212", std::move(detail));
                                }
                            }
                            for (FunctionId lifecycle : {type.defaultConstructor, type.destructor})
                                if (lifecycle)
                                {
                                    const auto function = functions_.find(lifecycle.value());
                                    if (function == functions_.end() || functionIsOpen(*function->second) ||
                                        function->second->ownerType != id || function->second->parameters.size() != 1)
                                        diagnose("WCPP1212", "object lifecycle requires a concrete receiver-only body");
                                }
                        }
                        if (type.nominalRepresentation == NominalRepresentation::NativePod &&
                            (!type.nativeBinding || type.nativeBinding->cppName.empty()))
                            diagnose("WCPP1105", "native POD type requires a C++ type binding");
                        if (type.nominalKind == NominalKind::Enum || type.nominalKind == NominalKind::Flagset)
                        {
                            const Type* underlying = module_.types.tryGet(type.enumUnderlyingType);
                            if (!underlying || !integerKind(underlying->kind) || type.enumCases.empty())
                                diagnose("WCPP1107",
                                         "enum/flagset requires canonical underlying-type and case layout metadata");
                        }
                        break;
                    default:
                        break;
                    }
                }
                for (const lowered::Global& global : module_.globals)
                    if (typeIsOpen(global.type))
                        diagnose("WCPP1108", "global value requires a concrete specialized type", global.source);
            }

            void validateWireBoundaries()
            {
                if (module_.contract.application)
                {
                    const auto& app = *module_.contract.application;
                    const auto& fields = module_.types.get(app.type).fields;
                    if (std::ranges::none_of(fields, [](const auto& f) { return f.name == "__exitRequested"; }) ||
                        std::ranges::none_of(fields, [](const auto& f) { return f.name == "__exitCode"; }))
                        diagnose("WCPP1214", "application requires canonical exit-state fields");
                    for (const auto& stage : app.stages)
                        if (stage.affinity == ApplicationAffinity::Worker)
                            diagnose("WCPP1214",
                                     "worker application stages require a thread-transfer lowering contract");
                }
                for (const auto& attribute : module_.contract.attributes)
                    if (attribute.targetFunction)
                        for (const auto& processor : attribute.processors)
                            if (processor.phase == AttributeProcessorPhase::Pre ||
                                processor.phase == AttributeProcessorPhase::Post ||
                                processor.phase == AttributeProcessorPhase::Finally ||
                                processor.phase == AttributeProcessorPhase::Around)
                            {
                                const Type* processorType = module_.types.tryGet(processor.processorType);
                                const auto hook = functions_.find(processor.hookFunction.value());
                                const auto target = functions_.find(attribute.targetFunction.value());
                                const bool validObject =
                                    processorType && processorType->nominalKind == NominalKind::Object;
                                const bool validHook = hook != functions_.end() &&
                                                       hook->second->ownerType == processor.processorType &&
                                                       !hook->second->parameters.empty();
                                if (!validObject || !validHook || target == functions_.end())
                                {
                                    diagnose("WCPP1215",
                                             "behavioral attribute requires a concrete processor object and pinned "
                                             "hook function",
                                             {}, attribute.targetFunction);
                                    continue;
                                }
                                if (processor.phase == AttributeProcessorPhase::Around && target->second->isAsync)
                                    diagnose("WCPP1215", "around processors are not valid on asynchronous functions",
                                             {}, attribute.targetFunction);
                            }
                for (const auto& function : module_.functions)
                {
                    if (functionIsOpen(function))
                        continue;
                    const bool exported = module_.contract.kind == ModuleKind::WioLibrary &&
                                          std::ranges::any_of(module_.contract.exports,
                                                              [&](const auto& e) { return e.function == function.id; });
                    if (!exported && !function.nativeBinding)
                        continue;
                    const auto& result = module_.types.get(function.returnType);
                    const bool async = result.kind == TypeKind::AsyncTask;
                    const bool callerBoundNativeResult =
                        function.nativeBinding && !exported && !function.isMethod && !function.isExtension &&
                        function.nativeBinding->receiver == NativeReceiverKind::None &&
                        result.kind == TypeKind::Reference &&
                        std::ranges::any_of(function.parameters,
                                            [&](const auto& parameter)
                                            {
                                                const auto& input = module_.types.get(parameter.type);
                                                return input.kind == TypeKind::Reference &&
                                                       input.arguments == result.arguments &&
                                                       (!result.isMutable || input.isMutable);
                                            });
                    bool unsafe = (result.kind == TypeKind::Reference && !callerBoundNativeResult) ||
                                  (async && module_.types.get(result.arguments.front()).kind == TypeKind::Reference);
                    for (const auto& parameter : function.parameters)
                        unsafe |= async && module_.types.get(parameter.type).kind == TypeKind::Reference;
                    if (unsafe)
                        diagnose(
                            "WCPP1213",
                            "wire ABI requires owned results and forbids ref/view parameters on asynchronous calls", {},
                            function.id);
                }
            }

            bool runtimeAsyncType(const TypeId id) const
            {
                const Type& type = module_.types.get(id);
                if (type.kind == TypeKind::AsyncTask || type.kind == TypeKind::Function)
                    return std::ranges::all_of(type.arguments,
                                               [&](TypeId argument) { return runtimeAsyncType(argument); });
                return type.kind == TypeKind::Void || type.kind == TypeKind::Bool || integerKind(type.kind) ||
                       type.kind == TypeKind::F32 || type.kind == TypeKind::F64 || type.kind == TypeKind::String ||
                       type.kind == TypeKind::Text || type.kind == TypeKind::Opaque;
            }

            bool runtimeAsyncBinding(const lowered::Function& function) const
            {
                // The in-process runtime uses exactly the same AsyncTask<T>
                // representation. This is not a general foreign/SDK adapter.
                if (!function.nativeBinding || function.nativeBinding->receiver != NativeReceiverKind::None ||
                    !function.nativeBinding->symbol.starts_with("wio::runtime::") ||
                    !runtimeAsyncType(function.returnType))
                    return false;
                const bool taskSignature =
                    module_.types.get(function.returnType).kind == TypeKind::AsyncTask ||
                    std::ranges::any_of(function.parameters, [&](const lowered::Parameter& parameter)
                                        { return module_.types.get(parameter.type).kind == TypeKind::AsyncTask; });
                if (!taskSignature)
                    return false;
                return std::ranges::all_of(function.parameters, [&](const lowered::Parameter& parameter)
                                           { return runtimeAsyncType(parameter.type); });
            }

            bool supportedOpcode(const lowered::Opcode opcode) const
            {
                switch (opcode)
                {
                case lowered::Opcode::GenericConstant:
                    return false;
                default:
                    return true;
                }
            }

            void validateInstructions()
            {
                for (const lowered::Function& function : module_.functions)
                {
                    if (functionIsOpen(function))
                        continue;
                    const auto functionValueTypes = valueTypesFor(function);
                    for (const lowered::BasicBlock& block : function.blocks)
                    {
                        for (const lowered::Instruction& instruction : block.instructions)
                        {
                            if (!supportedOpcode(instruction.opcode))
                                diagnose("WCPP1201",
                                         "opcode is not implemented by the WIR C++ backend: " +
                                             std::string(lowered::opcodeName(instruction.opcode)),
                                         instruction.source, function.id, block.id);
                            if (instruction.opcode == lowered::Opcode::IteratorCreate)
                            {
                                const Type* iterator = module_.types.tryGet(instruction.resultType);
                                const Type* source = iterator && iterator->arguments.size() == 1
                                                         ? module_.types.tryGet(iterator->arguments.front())
                                                         : nullptr;
                                const bool range = instruction.selector == "range.inclusive" ||
                                                   instruction.selector == "range.exclusive";
                                const bool valid =
                                    source &&
                                    (range ? integerKind(source->kind) && instruction.operands.size() == 3
                                           : (instruction.selector == "array" && source->kind == TypeKind::Array &&
                                              (instruction.operands.size() == 1 || instruction.operands.size() == 2)) ||
                                                 (instruction.selector == "dictionary" &&
                                                  source->kind == TypeKind::Dictionary &&
                                                  instruction.operands.size() == 1));
                                if (!valid)
                                    diagnose("WCPP1210", "iterator source or operand count is not supported",
                                             instruction.source, function.id, block.id);
                            }
                            if (instruction.opcode == lowered::Opcode::IteratorValue)
                            {
                                const auto value = instruction.operands.empty()
                                                       ? functionValueTypes.end()
                                                       : functionValueTypes.find(instruction.operands.front().value());
                                const Type* iterator =
                                    value == functionValueTypes.end() ? nullptr : module_.types.tryGet(value->second);
                                const Type* source = iterator && iterator->arguments.size() == 1
                                                         ? module_.types.tryGet(iterator->arguments.front())
                                                         : nullptr;
                                bool valid = source && instruction.selector == "__value__" &&
                                             (integerKind(source->kind) || source->kind == TypeKind::Array);
                                if (source && source->kind == TypeKind::Dictionary)
                                    valid = instruction.selector == "first" || instruction.selector == "second";
                                if (source && source->kind == TypeKind::Array)
                                {
                                    valid |= instruction.selector == "__index__";
                                    const Type* item = source->arguments.empty()
                                                           ? nullptr
                                                           : module_.types.tryGet(source->arguments.front());
                                    valid |=
                                        item && std::ranges::any_of(item->fields, [&](const FieldLayout& field)
                                                                    { return field.name == instruction.selector; });
                                }
                                if (!valid)
                                    diagnose("WCPP1210",
                                             "iterator projection is not supported: " + instruction.selector,
                                             instruction.source, function.id, block.id);
                            }
                            if (instruction.callee)
                            {
                                const auto callee = functions_.find(instruction.callee.value());
                                if (callee != functions_.end() && functionIsOpen(*callee->second) &&
                                    !(callee->second->isAbstract &&
                                      instruction.opcode == lowered::Opcode::InterfaceCall))
                                    diagnose("WCPP1209", "generic call requires a concrete specialized function body",
                                             instruction.source, function.id, block.id);
                            }
                            if (instruction.opcode == lowered::Opcode::IntrinsicCall &&
                                instruction.intrinsicFamily != IntrinsicFamily::Enum &&
                                instruction.intrinsicFamily != IntrinsicFamily::Flagset &&
                                instruction.intrinsicFamily != IntrinsicFamily::Pack &&
                                !(instruction.intrinsicFamily == IntrinsicFamily::AsyncTask &&
                                  (instruction.selector == "Poll" || instruction.selector == "Within")) &&
                                !wirIntrinsicHelper(instruction.intrinsicFamily, instruction.selector))
                            {
                                diagnose("WCPP1205",
                                         "intrinsic family is not implemented by this C++ backend slice: " +
                                             std::string(intrinsicFamilyName(instruction.intrinsicFamily)),
                                         instruction.source, function.id, block.id);
                            }
                            if (instruction.opcode == lowered::Opcode::IntrinsicCall &&
                                !supportedEnumIntrinsic(instruction))
                            {
                                diagnose("WCPP1206",
                                         "enum/flagset intrinsic is not recognized: " + instruction.selector,
                                         instruction.source, function.id, block.id);
                            }
                            if (instruction.opcode == lowered::Opcode::EnumConstant &&
                                !findEnumCase(instruction.targetType, instruction.selector))
                            {
                                diagnose("WCPP1207",
                                         "enum/flagset constant does not exist in canonical layout: " +
                                             instruction.selector,
                                         instruction.source, function.id, block.id);
                            }
                            if (instruction.opcode == lowered::Opcode::VariantTest ||
                                instruction.opcode == lowered::Opcode::VariantPayload)
                            {
                                const auto source = instruction.operands.empty()
                                                        ? functionValueTypes.end()
                                                        : functionValueTypes.find(instruction.operands.front().value());
                                const Type* variant =
                                    source == functionValueTypes.end() ? nullptr : module_.types.tryGet(source->second);
                                if (!variant || (variant->nominalValueModel != NominalValueModel::Option &&
                                                 variant->nominalValueModel != NominalValueModel::Result))
                                {
                                    diagnose("WCPP1208",
                                             "payload variants currently require canonical Option/Result layout",
                                             instruction.source, function.id, block.id);
                                }
                            }
                            if (instruction.opcode == lowered::Opcode::NativeInvoke)
                            {
                                const auto callee = functions_.find(instruction.callee.value());
                                if (callee == functions_.end() || !callee->second->nativeBinding ||
                                    functionIsOpen(*callee->second))
                                {
                                    diagnose(
                                        "WCPP1202",
                                        "native invocation requires an adapter thunk not implemented by this backend",
                                        instruction.source, function.id, block.id);
                                }
                            }
                            if (instruction.opcode == lowered::Opcode::ConstructComponent ||
                                instruction.opcode == lowered::Opcode::ConstructObject)
                            {
                                const Type* target = module_.types.tryGet(instruction.resultType);
                                if (target && instruction.opcode == lowered::Opcode::ConstructObject &&
                                    std::ranges::any_of(target->dispatchEntries, [](const DispatchEntry& entry)
                                                        { return !entry.implementation; }))
                                    diagnose("WCPP1211", "cannot construct an object with abstract method contracts",
                                             instruction.source, function.id, block.id);
                                if (instruction.callee)
                                {
                                    const auto body = functions_.find(instruction.callee.value());
                                    bool valid =
                                        body != functions_.end() && body->second->ownerType == instruction.resultType &&
                                        body->second->parameters.size() == instruction.signatureTypes.size() + 1 &&
                                        module_.types.get(body->second->returnType).kind == TypeKind::Void;
                                    for (std::size_t p = 0; valid && p < instruction.signatureTypes.size(); ++p)
                                        valid = body->second->parameters[p + 1].type == instruction.signatureTypes[p];
                                    if (!valid)
                                        diagnose("WCPP1203",
                                                 "constructor identity does not match its canonical argument signature",
                                                 instruction.source, function.id, block.id);
                                }
                                bool aggregateCompatible =
                                    valueModelConstructorCompatible(target, instruction, functionValueTypes);
                                if (target && target->nominalValueModel == NominalValueModel::Regular)
                                    aggregateCompatible = instruction.operands.empty() ||
                                                          target->fields.size() == instruction.operands.size();
                                if (module_.contract.application && instruction.operands.empty() &&
                                    instruction.resultType == module_.contract.application->type)
                                    aggregateCompatible = true;
                                for (std::size_t index = 0; aggregateCompatible && index < instruction.operands.size();
                                     ++index)
                                {
                                    if (target->nominalValueModel != NominalValueModel::Regular)
                                        break;
                                    const auto value = functionValueTypes.find(instruction.operands[index].value());
                                    aggregateCompatible = value != functionValueTypes.end() &&
                                                          value->second == target->fields[index].type;
                                }
                                if (!aggregateCompatible && !instruction.callee)
                                    diagnose("WCPP1203",
                                             "constructor '" + instruction.selector +
                                                 "' requires a callable constructor adapter; only canonical field-wise "
                                                 "construction is enabled (operands=" +
                                                 std::to_string(instruction.operands.size()) +
                                                 ", fields=" + std::to_string(target ? target->fields.size() : 0) + ")",
                                             instruction.source, function.id, block.id);
                            }
                        }
                    }
                }
            }

            static bool integerKind(const TypeKind kind)
            {
                return kind == TypeKind::I8 || kind == TypeKind::I16 || kind == TypeKind::I32 ||
                       kind == TypeKind::I64 || kind == TypeKind::ISize || kind == TypeKind::U8 ||
                       kind == TypeKind::U16 || kind == TypeKind::U32 || kind == TypeKind::U64 ||
                       kind == TypeKind::USize || kind == TypeKind::Byte;
            }

            bool supportedEnumIntrinsic(const lowered::Instruction& instruction) const
            {
                if (instruction.intrinsicFamily == IntrinsicFamily::Enum)
                    return instruction.selector == "Name" || instruction.selector == "Value" ||
                           instruction.selector == "IsValid";
                if (instruction.intrinsicFamily == IntrinsicFamily::Flagset)
                    return instruction.selector == "Name" || instruction.selector == "Has" ||
                           instruction.selector == "HasAny" || instruction.selector == "With" ||
                           instruction.selector == "Without" || instruction.selector == "Toggle" ||
                           instruction.selector == "Clear";
                return true;
            }

            bool valueModelConstructorCompatible(const Type* target, const lowered::Instruction& instruction,
                                                 const std::unordered_map<std::uint32_t, TypeId>& valueTypes) const
            {
                if (!target)
                    return false;
                if (target->nominalValueModel == NominalValueModel::Option)
                {
                    if (target->fields.size() < 2 || target->arguments.empty())
                        return false;
                    if (instruction.operands.empty())
                        return true;
                    const auto operandType = valueTypes.find(instruction.operands.front().value());
                    return instruction.operands.size() == 1 && operandType != valueTypes.end() &&
                           operandType->second == target->arguments.front();
                }
                if (target->nominalValueModel == NominalValueModel::Result)
                {
                    if (target->fields.size() < 3 || target->arguments.empty() || instruction.operands.size() != 1)
                        return false;
                    const auto operandType = valueTypes.find(instruction.operands.front().value());
                    return operandType != valueTypes.end() && (operandType->second == target->arguments.front() ||
                                                               operandType->second == target->fields[2].type);
                }
                return true;
            }

            std::unordered_map<std::uint32_t, TypeId> valueTypesFor(const lowered::Function& function) const
            {
                std::unordered_map<std::uint32_t, TypeId> result;
                for (const lowered::Parameter& parameter : function.parameters)
                    result[parameter.id.value()] = parameter.type;
                for (const lowered::BasicBlock& block : function.blocks)
                {
                    for (const lowered::Parameter& parameter : block.parameters)
                        result[parameter.id.value()] = parameter.type;
                    for (const lowered::Instruction& instruction : block.instructions)
                        if (instruction.result)
                            result[instruction.result.value()] = instruction.resultType;
                }
                return result;
            }

            static bool structuralType(const TypeKind kind)
            {
                return kind == TypeKind::PackStorage || kind == TypeKind::Reference || kind == TypeKind::Nullable ||
                       kind == TypeKind::Array || kind == TypeKind::Dictionary || kind == TypeKind::Function ||
                       kind == TypeKind::AsyncTask || kind == TypeKind::Iterator;
            }

            std::size_t structuralDepth(const TypeId id, std::set<std::uint32_t>& visiting) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type || !structuralType(type->kind) || !visiting.insert(id.value()).second)
                    return 0;
                std::size_t depth = 1;
                for (const TypeId argument : type->arguments)
                    depth = std::max(depth, 1 + structuralDepth(argument, visiting));
                visiting.erase(id.value());
                return depth;
            }

            std::size_t structuralDepth(const TypeId id) const
            {
                std::set<std::uint32_t> visiting;
                return structuralDepth(id, visiting);
            }

            std::string structuralAlias(const TypeId id) const
            {
                return "_wio_type" + std::to_string(id.value());
            }

            std::string cppType(const TypeId id) const
            {
                if (!cppTypeCacheEnabled_ || !id || id.value() >= cppTypeCache_.size())
                    return structuralAliases_.contains(id.value()) ? structuralAlias(id) : cppTypeRaw(id);
                if (cppTypeCacheReady_[id.value()])
                    return cppTypeCache_[id.value()];
                std::string result = structuralAliases_.contains(id.value()) ? structuralAlias(id) : cppTypeRaw(id);
                cppTypeCache_[id.value()] = result;
                cppTypeCacheReady_[id.value()] = true;
                return result;
            }

            std::string cppTypeRaw(const TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type)
                    return "void";
                switch (type->kind)
                {
                case TypeKind::Void:
                    return "void";
                case TypeKind::Bool:
                    return "bool";
                case TypeKind::I8:
                    return "std::int8_t";
                case TypeKind::I16:
                    return "std::int16_t";
                case TypeKind::I32:
                    return "std::int32_t";
                case TypeKind::I64:
                    return "std::int64_t";
                case TypeKind::ISize:
                    return "std::ptrdiff_t";
                case TypeKind::U8:
                case TypeKind::Byte:
                    return "std::uint8_t";
                case TypeKind::U16:
                    return "std::uint16_t";
                case TypeKind::U32:
                    return "std::uint32_t";
                case TypeKind::Char:
                    return "char";
                case TypeKind::U64:
                    return "std::uint64_t";
                case TypeKind::USize:
                    return "std::size_t";
                case TypeKind::F32:
                    return "float";
                case TypeKind::F64:
                    return "double";
                case TypeKind::String:
                    return "std::string";
                case TypeKind::Text:
                    return "wio::runtime::Text";
                case TypeKind::Any:
                    return "wio::runtime::Any";
                case TypeKind::Opaque:
                    return "void*";
                case TypeKind::ConstValue:
                    return "std::integral_constant<std::int64_t, " + type->name + ">";
                case TypeKind::PackStorage:
                {
                    std::string value = "std::tuple<";
                    for (std::size_t i = 0; i < type->arguments.size(); ++i)
                    {
                        if (i)
                            value += ", ";
                        value += cppType(type->arguments[i]);
                    }
                    return value + ">";
                }
                case TypeKind::Named:
                    if (type->nominalRepresentation == NominalRepresentation::NativePod)
                    {
                        std::string name = type->nativeBinding->cppName;
                        if (!type->arguments.empty() && name.find('<') == std::string::npos)
                        {
                            name += '<';
                            for (std::size_t i = 0; i < type->arguments.size(); ++i)
                            {
                                if (i)
                                    name += ", ";
                                const auto argument = type->arguments[i];
                                const auto& layout = module_.types.get(argument);
                                name += layout.kind == TypeKind::ConstValue ? layout.name : cppType(argument);
                            }
                            name += '>';
                        }
                        return name;
                    }
                    if (type->nominalKind == NominalKind::Object || type->nominalKind == NominalKind::Interface)
                        return "wio::runtime::Ref<" + objectName(id) + ">";
                    if (type->nominalKind == NominalKind::Enum || type->nominalKind == NominalKind::Flagset)
                        return typeName(id);
                    return typeName(id);
                case TypeKind::Reference:
                    return "wio::wir_backend::Place<" + cppType(type->arguments.front()) + ">";
                case TypeKind::Nullable:
                    if (module_.types.get(type->arguments.front()).kind == TypeKind::Opaque)
                        return cppType(type->arguments.front());
                    return "std::optional<" + cppType(type->arguments.front()) + ">";
                case TypeKind::Array:
                    if (type->staticExtent && type->name != "literal")
                        return "std::array<" + cppType(type->arguments.front()) + ", " +
                               std::to_string(*type->staticExtent) + ">";
                    return "std::vector<" + cppType(type->arguments.front()) + ">";
                case TypeKind::Dictionary:
                    return (type->name == "ordered" ? "std::map<" : "std::unordered_map<") +
                           cppType(type->arguments[0]) + ", " + cppType(type->arguments[1]) + ">";
                case TypeKind::Function:
                {
                    std::string value = "std::function<" + cppType(type->arguments.back()) + "(";
                    for (std::size_t i = 0; i + 1 < type->arguments.size(); ++i)
                    {
                        if (i)
                            value += ", ";
                        value += cppType(type->arguments[i]);
                    }
                    return value + ")>";
                }
                case TypeKind::AsyncTask:
                    return "wio::runtime::AsyncTask<" + cppType(type->arguments.front()) + ">";
                case TypeKind::Iterator:
                    return "wio::wir_backend::Iterator<" + cppType(type->arguments.front()) + ">";
                default:
                    return "void";
                }
            }

            void emitStructuralAlias(const TypeId id)
            {
                const Type* type = module_.types.tryGet(id);
                if (!type || !structuralType(type->kind) || structuralAliases_.contains(id.value()) || typeIsOpen(id) ||
                    structuralDepth(id) < 8)
                    return;
                for (const TypeId argument : type->arguments)
                    emitStructuralAlias(argument);
                output_ << "using " << structuralAlias(id) << " = " << cppTypeRaw(id) << ";\n";
                structuralAliases_.insert(id.value());
            }

            void emitStructuralAliases()
            {
                for (std::size_t index = 0; index < module_.types.size(); ++index)
                    emitStructuralAlias(TypeId{static_cast<TypeId::ValueType>(index)});
                if (!structuralAliases_.empty())
                    output_ << '\n';
            }

            std::string legacyMangledType(const TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type)
                    return "unknown";
                std::string spelling;
                if (!type->name.empty())
                    spelling = type->name;
                else if (type->kind == TypeKind::Reference && type->arguments.size() == 1)
                    spelling =
                        std::string(type->isMutable ? "ref " : "view ") + legacyMangledType(type->arguments.front());
                else if (type->kind == TypeKind::Nullable && type->arguments.size() == 1)
                    spelling = legacyMangledType(type->arguments.front()) + "?";
                else if (type->kind == TypeKind::Array && type->arguments.size() == 1)
                    spelling = type->staticExtent ? "[" + legacyMangledType(type->arguments.front()) + "; " +
                                                        std::to_string(*type->staticExtent) + "]"
                                                  : legacyMangledType(type->arguments.front()) + "[]";
                else
                    spelling = std::string(typeKindName(type->kind));

                if (type->kind == TypeKind::Named && !type->arguments.empty())
                {
                    spelling += '<';
                    for (std::size_t index = 0; index < type->arguments.size(); ++index)
                    {
                        if (index)
                            spelling += ',';
                        spelling += legacyMangledType(type->arguments[index]);
                    }
                    spelling += '>';
                }
                for (char& character : spelling)
                    switch (character)
                    {
                    case ' ':
                    case '(':
                    case ')':
                    case ',':
                    case '<':
                    case '>':
                    case '-':
                    case '.':
                    case ':':
                        character = '_';
                        break;
                    case '[':
                        character = 'A';
                        break;
                    case ']':
                        character = 'E';
                        break;
                    case ';':
                        character = 'S';
                        break;
                    case '*':
                        character = 'P';
                        break;
                    case '&':
                        character = 'R';
                        break;
                    case '?':
                        character = 'N';
                        break;
                    default:
                        break;
                    }
                return spelling;
            }

            std::string legacyMethodName(const MethodLayout& method, const lowered::Function& implementation) const
            {
                const lowered::Function* declaration = &implementation;
                if (implementation.genericOrigin)
                {
                    const auto origin = functions_.find(implementation.genericOrigin.value());
                    if (origin != functions_.end())
                        declaration = origin->second;
                }
                std::string name = "_WF_" + safeIdentifier(method.name);
                for (std::size_t index = 1; index < declaration->parameters.size(); ++index)
                    name += "_" + legacyMangledType(declaration->parameters[index].type);
                return name;
            }

            const lowered::Function* concreteMethod(const MethodLayout& method) const
            {
                const auto found = functions_.find(method.function.value());
                return found != functions_.end() && !functionIsOpen(*found->second) && found->second->isMethod &&
                               !found->second->isAbstract && !found->second->parameters.empty()
                           ? found->second
                           : nullptr;
            }

            std::string placeValueType(const TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                return type && type->kind == TypeKind::Reference && type->arguments.size() == 1
                           ? cppType(type->arguments.front())
                           : cppType(id);
            }

            std::string enumRawLiteral(const Type& type, const std::uint64_t rawValue) const
            {
                const Type* underlying = module_.types.tryGet(type.enumUnderlyingType);
                const bool signedValue =
                    underlying && (underlying->kind == TypeKind::I8 || underlying->kind == TypeKind::I16 ||
                                   underlying->kind == TypeKind::I32 || underlying->kind == TypeKind::I64 ||
                                   underlying->kind == TypeKind::ISize);
                if (!signedValue)
                    return std::to_string(rawValue) + "ULL";
                const std::int64_t value = static_cast<std::int64_t>(rawValue);
                if (value == std::numeric_limits<std::int64_t>::min())
                    return "(-9223372036854775807LL - 1LL)";
                return std::to_string(value) + "LL";
            }

            std::string enumCaseExpression(const TypeId id, const EnumCaseLayout& enumCase) const
            {
                const Type& type = module_.types.get(id);
                return "static_cast<" + cppType(id) + ">(static_cast<" + cppType(type.enumUnderlyingType) + ">(" +
                       enumRawLiteral(type, enumCase.rawValue) + "))";
            }

            const EnumCaseLayout* findEnumCase(const TypeId id, const std::string_view name) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type)
                    return nullptr;
                const auto found = std::ranges::find(type->enumCases, name, &EnumCaseLayout::name);
                return found == type->enumCases.end() ? nullptr : &*found;
            }

            void emitPreamble()
            {
                if (options_.deferModuleGlobals && !module_.globals.empty())
                    output_ << "#include <wir_module_globals.h>\n#include <wio_module_globals.h>\n";
                output_ << "#include <wir_application.h>\n#include <wio_native_reflection.h>\n#include "
                           "<type_reflection.h>\n";
                output_
                    << "// Generated by the Wio compiler.\n"
                    << "// Canonical Lowered WIR C++ backend.\n"
                       "#include <array>\n#include <cstddef>\n#include <cstdint>\n#include <functional>\n#include "
                       "<iostream>\n#include <limits>\n"
                       "#include <map>\n#include <memory>\n#include <mutex>\n#include <atomic>\n#include "
                       "<optional>\n#include <sstream>\n"
                       "#include <stdexcept>\n#include <string>\n#include <tuple>\n#include <type_traits>\n"
                       "#include <unordered_map>\n#include <utility>\n#include <vector>\n"
                       "#include <any.h>\n#include <entry_args.h>\n#include <intrinsics.h>\n#include <ref.h>\n#include "
                       "<std_async.h>\n#include <text.h>\n#include <wir_iterator.h>\n#include <wir_async.h>\n"
                       "#include <wir_inline_place.h>\n#include <integer_format.h>\n#include <value_format.h>\n"
                       "#include <formatted_size.h>\n#include <rendered_integer.h>\n#include <fit.h>\n";
                output_ << "#include <wir_abi.h>\n#include <wir_task_abi.h>\n#include <wir_native.h>\n#include "
                           "<module_api.h>\n#include "
                           "<wio_values.h>\n#include "
                           "<wio_module_contract.h>\n";
                std::set<std::string> headers;
                for (const Type& type : module_.types.types())
                    if (type.nativeBinding && !type.nativeBinding->header.empty())
                        headers.insert(type.nativeBinding->header);
                for (const lowered::Function& function : module_.functions)
                    if (function.nativeBinding && !function.nativeBinding->header.empty())
                        headers.insert(function.nativeBinding->header);
                for (const ModuleImport& import : module_.contract.imports)
                    if (import.kind == ModuleImportKind::NativeHeader && !import.sourcePath.empty())
                        headers.insert(import.sourcePath);
                for (const std::string& header : headers)
                    output_ << "#include \"" << header << "\"\n";

                output_ << R"CPP(
namespace wio::wir_backend {
struct SkipConstructor {};
struct SkipHostedConstructor {};
struct ResultFailure {};
template<class To, class From> To numeric_fit(const From value) {
    return wio::FitNumeric<To>(value);
}
template<class T> class ScalarPlace
{
    static_assert(std::is_arithmetic_v<T>);

public:
    static ScalarPlace local()
    {
        return {};
    }

    T& read()
    {
        if (!initialized_)
            throw std::runtime_error("read from uninitialized Wio place");
        return value_;
    }

    const T& read() const
    {
        return const_cast<ScalarPlace*>(this)->read();
    }

    void write(T value)
    {
        value_ = value;
        initialized_ = true;
    }

    void clear()
    {
        initialized_ = false;
    }

private:
    T value_{};
    bool initialized_ = false;
};
template<class T> class Place {
public:
    static Place local() {
        Place place;
        place.owner_ = std::make_shared<std::optional<T>>();
        return place;
    }
    static Place borrow(T& value) { Place place; place.pointer_ = &value; place.lifetime_ = activeCallbackBorrow; return place; }
    template<class U> static Place borrowProxy(U value) {
        Place place;
        place.reader_ = [value]() mutable { return static_cast<T>(value); };
        place.writer_ = [value](T replacement) mutable { value = std::move(replacement); };
        return place;
    }
    static Place borrowView(const T& value) { auto place = borrow(const_cast<T&>(value)); place.readOnly_ = true; return place; }
    T& read() {
        validateBorrow();
        if (pointer_) return *pointer_;
        if (reader_) { cached_ = reader_(); return *cached_; }
        if (!owner_ || !owner_->has_value()) throw std::runtime_error("read from uninitialized Wio place");
        return owner_->value();
    }
    const T& read() const { return const_cast<Place*>(this)->read(); }
    // Only real handle/local cells have stable borrow identity. Proxy
    // projections do not participate in the native object reference bridge.
    bool canRebind() const { return !readOnly_ && (pointer_ || owner_); }
    bool hasStorageCell() const { return pointer_ || owner_; }
    const void* borrowIdentity() const {
        validateBorrow();
        if (pointer_) return pointer_;
        return owner_.get();
    }
    Place asView() const { auto place = *this; place.readOnly_ = true; return place; }
    Place withCallbackLifetime() const { auto place = *this; place.lifetime_ = activeCallbackBorrow; return place; }
    T take() {
        if (readOnly_) throw std::runtime_error("move through a Wio view");
        T value = std::move(read());
        clear();
        return value;
    }
    void write(T value) {
        validateBorrow();
        if (readOnly_) throw std::runtime_error("write through a Wio view");
        if (pointer_) *pointer_ = std::move(value);
        else if (writer_) { writer_(value); cached_ = std::move(value); }
        else { if (!owner_) owner_ = std::make_shared<std::optional<T>>(); *owner_ = std::move(value); }
    }
    void clear() { validateBorrow(); if (readOnly_) throw std::runtime_error("clear through a Wio view"); if (pointer_) *pointer_ = T{}; else if (writer_) { writer_(T{}); cached_.reset(); } else if (owner_) owner_->reset(); }
    void rejectCallbackCapture() const { if (lifetime_) throw std::runtime_error("Invocation-scoped native callback borrows cannot be captured"); }
private:
    std::shared_ptr<CallbackBorrowLifetime> lifetime_;
    void validateBorrow() const { if (lifetime_ && !lifetime_->active.load(std::memory_order_acquire)) throw std::runtime_error("expired native callback borrow"); }
    std::shared_ptr<std::optional<T>> owner_;
    T* pointer_ = nullptr;
    std::function<T()> reader_;
    std::function<void(T)> writer_;
    std::optional<T> cached_;
    bool readOnly_ = false;
};
template<class T> T& value_base(T& value) { return value; }
template<class T> T& value_base(wio::runtime::Ref<T>& value) { return *value; }
template<class T> decltype(auto) value_base(Place<T>& value) { return value_base(value.read()); }
template<class T, class U> wio::runtime::Ref<T> checked_ref_cast(const wio::runtime::Ref<U>& value) {
    if (auto* casted = dynamic_cast<T*>(value.Get())) return wio::runtime::Ref<T>(casted);
    return {};
}
// Object places borrow handles (or raw self), never manufacture an owning
// self-reference. Local storage still owns exactly one ordinary Ref<T>.
template<class T> class Place<wio::runtime::Ref<T>> {
    using Handle = wio::runtime::Ref<T>;
    std::shared_ptr<std::optional<Handle>> owner_;
    Handle* handle_ = nullptr;
    T* raw_ = nullptr;
    mutable std::optional<Handle> rawHandle_;
    std::shared_ptr<CallbackBorrowLifetime> lifetime_;
    void validateBorrow() const { if (lifetime_ && !lifetime_->active.load(std::memory_order_acquire)) throw std::runtime_error("expired native callback borrow"); }
    bool readOnly_ = false;
public:
    static Place local() { Place p; p.owner_ = std::make_shared<std::optional<Handle>>(); return p; }
    static Place borrow(Handle& h) { Place p; p.handle_ = &h; p.lifetime_ = activeCallbackBorrow; return p; }
    static Place borrowView(const Handle& h) { auto p = borrow(const_cast<Handle&>(h)); p.readOnly_ = true; return p; }
    static Place raw(T* value) { Place p; p.raw_ = value; p.lifetime_ = activeCallbackBorrow; return p; }
    T* Get() const {
        validateBorrow();
        if (handle_) return handle_->Get();
        if (owner_) { if (!*owner_) throw std::runtime_error("read from uninitialized Wio object place"); return owner_->value().Get(); }
        return raw_;
    }
    Handle& read() {
        validateBorrow();
        if (handle_) return *handle_;
        if (owner_) { if (!*owner_) throw std::runtime_error("read from uninitialized Wio object place"); return owner_->value(); }
        if (!rawHandle_) rawHandle_ = Handle(raw_);
        return *rawHandle_;
    }
    const Handle& read() const { return const_cast<Place*>(this)->read(); }
    bool canRebind() const { return !readOnly_ && (handle_ || owner_); }
    bool hasStorageCell() const { return handle_ || owner_; }
    const void* borrowIdentity() const {
        validateBorrow();
        if (handle_) return handle_;
        if (owner_) return owner_.get();
        return raw_;
    }
    Place asView() const { auto place = *this; place.readOnly_ = true; return place; }
    Place withCallbackLifetime() const { auto place = *this; place.lifetime_ = activeCallbackBorrow; return place; }
    void write(Handle value) {
        validateBorrow();
        if (readOnly_) throw std::runtime_error("write through a Wio view");
        if (handle_) *handle_ = std::move(value);
        else if (owner_) *owner_ = std::move(value);
        else throw std::runtime_error("rebind of raw Wio self");
    }
    void clear() { validateBorrow(); if (readOnly_) throw std::runtime_error("clear through a Wio view"); if (handle_) handle_->Reset(); else if (owner_) owner_->reset(); }
    void rejectCallbackCapture() const { if (lifetime_) throw std::runtime_error("Invocation-scoped native callback borrows cannot be captured"); }
    Handle take() { auto value = read(); clear(); return value; }
};
template<class T> T& value_base(Place<wio::runtime::Ref<T>>& value) {
    if (!value.Get()) throw std::runtime_error("null Wio object access");
    return *value.Get();
}
template<class T> T* object_ptr(const wio::runtime::Ref<T>& value) { return value.Get(); }
template<class T> T* object_ptr(const Place<wio::runtime::Ref<T>>& value) { return value.Get(); }
template<class T> struct ObjectBorrow {
    T* pointer;
    T* Get() const { return pointer; }
    T* operator->() const { return pointer; }
    ObjectBorrow asView() const { return *this; }
    operator wio::runtime::Ref<T>() const { return wio::runtime::Ref<T>(pointer); }
};
template<class T> ObjectBorrow<T> checkedObjectReceiver(T* value) {
    if (activeCallbackBorrow && !activeCallbackBorrow->active.load(std::memory_order_acquire))
        throw std::runtime_error("expired native callback borrow");
    return {value};
}
template<class T> T* object_ptr(const ObjectBorrow<T>& value) { return value.Get(); }
template<class T> T& value_base(ObjectBorrow<T>& value) { if (!value.Get()) throw std::runtime_error("null Wio object access"); return *value.Get(); }
template<class T> auto object_ptr(const std::optional<T>& value) { return value ? object_ptr(*value) : nullptr; }
template<class T, class U> T* object_cast(const U& value) { return dynamic_cast<T*>(object_ptr(value)); }
template<class T, class U> T* require_object_cast(const U& value) {
    auto* result = object_cast<T>(value);
    if (!result) throw std::runtime_error("Wio object fit target mismatch");
    return result;
}
template<class T> wio::runtime::RefCountedObject* object_identity(const T& value) { return object_ptr(value); }
template<class T> bool nullable_equal(const std::optional<T>& left, const std::optional<T>& right) {
    if (left.has_value() != right.has_value()) return false;
    if (!left) return true;
    if constexpr (requires { static_cast<bool>(*left == *right); }) return static_cast<bool>(*left == *right);
    else if constexpr (requires { std::addressof(left->read()); std::addressof(right->read()); })
        return std::addressof(left->read()) == std::addressof(right->read());
    else return false;
}
inline std::string stringify(const bool value) { return value ? "true" : "false"; }
inline std::string stringify(const std::int8_t value) { return std::to_string(static_cast<std::int32_t>(value)); }
inline std::string stringify(const std::uint8_t value) { return std::to_string(static_cast<std::uint32_t>(value)); }
inline std::string stringify(const std::string& value) { return value; }
inline std::string stringify(const wio::runtime::Text& value) { return value.Utf8(); }
template<class T> std::string stringify(const T& value) {
    if constexpr (std::is_enum_v<T>) {
        return stringify(static_cast<std::underlying_type_t<T>>(value));
    } else if constexpr (std::is_integral_v<T> && !std::is_same_v<T, bool> && !std::is_same_v<T, char>) {
        return wio::runtime::StringifyInteger(value);
    } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
        return wio::runtime::StringifyFloating(value);
    } else if constexpr (requires(std::ostringstream& stream) { stream << value; }) {
        std::ostringstream stream;
        stream << value;
        return std::move(stream).str();
    } else {
        static_assert(!sizeof(T), "Wio value has no string conversion");
    }
}
template<class T> std::string stringify(const wio::runtime::Ref<T>& value)
    requires requires(T* pointer) { pointer->_WF_ToString(); }
{
    if (!value.Get()) return "null";
    return value.Get()->_WF_ToString();
}
template<class T> std::string stringify(const ObjectBorrow<T>& value)
    requires requires(T* pointer) { pointer->_WF_ToString(); }
{
    if (!value.Get()) return "null";
    return value.Get()->_WF_ToString();
}
template<class T> std::string stringify(const std::vector<T>& values) {
    std::string result = "[";
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index != 0) result += ", ";
        result += stringify(values[index]);
    }
    return result + "]";
}
template<class K, class V, class Compare, class Allocator>
std::string stringify(const std::map<K, V, Compare, Allocator>& values) {
    std::string result = "{";
    std::size_t index = 0;
    for (const auto& [key, value] : values) {
        if (index++ != 0) result += ", ";
        result += stringify(key) + ": " + stringify(value);
    }
    return result + "}";
}
template<class K, class V, class Hash, class Equal, class Allocator>
std::string stringify(const std::unordered_map<K, V, Hash, Equal, Allocator>& values) {
    std::string result = "{";
    std::size_t index = 0;
    for (const auto& [key, value] : values) {
        if (index++ != 0) result += ", ";
        result += stringify(key) + ": " + stringify(value);
    }
    return result + "}";
}
template<class T> void append_formatted(std::string& target, const T& value) {
    if constexpr (wio::runtime::IsBasicFormattable<T>) {
        if constexpr (wio::runtime::IsBasicFormatContainer<T>) {
            // Native numeric facets can be stateful. Keep the established
            // container evaluation order/facet callbacks outside classic locale.
            if (std::locale() != std::locale::classic()) {
                target.append(stringify(value));
                return;
            }
        }
        wio::runtime::AppendBasicFormatted(target, value);
    } else {
        target.append(stringify(value));
    }
}
template<class T> std::string format_single(const T& value) {
    if constexpr (wio::runtime::IsBasicFormattable<T>) {
        // Preserve direct builtin append and live container locale policy.
        std::string result;
        append_formatted(result, value);
        return result;
    } else {
        // No affixes: avoid another assembly buffer. Native formatters may
        // reserve far more than they write; do not retain that excess in an
        // escaping result. Subtraction avoids overflow in the 2x comparison.
        auto result = stringify(value);
        if (result.capacity() - result.size() > result.size()) return std::string(result);
        return result;
    }
}
template<class T> void append_formatted_literal_tail(std::string& target, const T& value, std::string_view tail) {
    if constexpr (wio::runtime::IsBasicFormattable<T>) {
        append_formatted(target, value);
        target.append(tail);
    } else {
        // Finish native/user formatting once before reading lengths. The tail
        // is an independent literal emitted by the backend, never a target view.
        const auto rendered = stringify(value);
        const auto required = wio::runtime::detail::CheckedFormattedSize(
            target.max_size(), target.size(), rendered.size(), tail.size());
        if (required > target.capacity()) target.reserve(required);
        target.append(rendered);
        target.append(tail);
    }
}
}

)CPP";
            }

            std::vector<TypeId> nominalOrder() const
            {
                // Inline constructors/destructors instantiate container element
                // operations on libc++. A forward declaration is not sufficient
                // even though GCC may postpone that instantiation.
                const auto count = module_.types.size();
                std::vector<bool> eligible(count), emitted(count);
                std::vector<std::set<TypeId>> hard(count), soft(count), hardUsers(count), softUsers(count);
                std::size_t nominalCount = 0;
                for (std::size_t index = 0; index < count; ++index)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    const auto& type = module_.types.get(id);
                    eligible[index] = !typeIsOpen(id) && type.kind == TypeKind::Named &&
                        type.nominalRepresentation == NominalRepresentation::Wio &&
                        type.nominalKind != NominalKind::Enum && type.nominalKind != NominalKind::Flagset;
                    if (eligible[index]) ++nominalCount;
                }
                for (std::size_t index = 0; index < count; ++index)
                {
                    if (!eligible[index]) continue;
                    const auto& type = module_.types.types()[index];
                    for (const auto base : type.baseTypes)
                        if (eligible[base.value()]) hard[index].insert(base);
                    std::set<std::pair<TypeId, bool>> visited;
                    auto dependency = [&](auto&& self, TypeId id, bool layout) -> void
                    {
                        if (!visited.emplace(id, layout).second) return;
                        const auto& field = module_.types.get(id);
                        if (field.kind == TypeKind::Named)
                        {
                            // Ref<Object> fields do not require the pointee body.
                            if (eligible[id.value()] && field.nominalKind == NominalKind::Component)
                                (layout ? hard[index] : soft[index]).insert(id);
                            return;
                        }
                        if (field.kind == TypeKind::Array)
                        {
                            const bool fixed = field.staticExtent && field.name != "literal";
                            for (const auto argument : field.arguments) self(self, argument, layout && fixed);
                        }
                        else if (field.kind == TypeKind::Dictionary)
                        {
                            for (const auto argument : field.arguments) self(self, argument, false);
                        }
                        else if (field.kind == TypeKind::PackStorage || field.kind == TypeKind::Nullable)
                        {
                            for (const auto argument : field.arguments) self(self, argument, layout);
                        }
                    };
                    for (const auto& field : type.fields) dependency(dependency, field.type, true);
                    for (const auto id : hard[index]) soft[index].erase(id);
                    const TypeId owner{static_cast<TypeId::ValueType>(index)};
                    for (const auto id : hard[index]) hardUsers[id.value()].insert(owner);
                    for (const auto id : soft[index]) softUsers[id.value()].insert(owner);
                }

                std::vector<TypeId> order;
                std::set<TypeId> ready, complete;
                for (std::size_t index = 0; index < count; ++index)
                {
                    if (!eligible[index] || !hard[index].empty()) continue;
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    ready.insert(id);
                    if (soft[index].empty()) complete.insert(id);
                }
                while (!ready.empty())
                {
                    // Recursive dynamic containers are weak dependencies. Break
                    // only such a cycle, never an inheritance/by-value edge.
                    const auto id = complete.empty() ? *ready.begin() : *complete.begin();
                    ready.erase(id);
                    complete.erase(id);
                    emitted[id.value()] = true;
                    order.push_back(id);
                    auto release = [&](TypeId user)
                    {
                        if (emitted[user.value()] || !hard[user.value()].empty()) return;
                        ready.insert(user);
                        if (soft[user.value()].empty()) complete.insert(user);
                    };
                    for (const auto user : hardUsers[id.value()])
                    {
                        hard[user.value()].erase(id);
                        release(user);
                    }
                    for (const auto user : softUsers[id.value()])
                    {
                        soft[user.value()].erase(id);
                        release(user);
                    }
                }
                // Malformed strong layout cycles retain a deterministic native
                // diagnostic; they must not hang the ordering pass.
                if (order.size() != nominalCount)
                    for (std::size_t index = 0; index < count; ++index)
                        if (eligible[index] && !emitted[index])
                            order.push_back(TypeId{static_cast<TypeId::ValueType>(index)});
                return order;
            }

            static std::string dispatchName(TypeId contract, std::uint32_t slot)
            {
                return "_dispatch_" + std::to_string(contract.value()) + "_" + std::to_string(slot);
            }

            TypeId nominalType(TypeId id) const
            {
                while (module_.types.get(id).kind == TypeKind::Reference ||
                       module_.types.get(id).kind == TypeKind::Nullable)
                    id = module_.types.get(id).arguments.front();
                return id;
            }

            const MethodLayout& dispatchMethod(const DispatchEntry& entry) const
            {
                const auto& methods = module_.types.get(entry.contractType).methods;
                return *std::ranges::find(methods, entry.slot, &MethodLayout::slot);
            }

            std::string dispatchSignature(const DispatchEntry& entry, const std::string& owner = {}) const
            {
                const auto implementation =
                    entry.implementation ? functions_.find(entry.implementation.value()) : functions_.end();
                const bool concreteImplementation = implementation != functions_.end() &&
                                                    !functionIsOpen(*implementation->second) &&
                                                    !implementation->second->parameters.empty();
                const auto& method = dispatchMethod(entry);
                const TypeId returnType =
                    concreteImplementation ? implementation->second->returnType : method.returnType;
                const std::size_t parameterCount = concreteImplementation
                                                       ? implementation->second->parameters.size() - 1
                                                       : method.parameterTypes.size();
                std::string result =
                    cppType(returnType) + " " + owner + dispatchName(entry.contractType, entry.slot) + "(";
                for (std::size_t i = 0; i < parameterCount; ++i)
                {
                    if (i)
                        result += ", ";
                    const TypeId parameterType = concreteImplementation ? implementation->second->parameters[i + 1].type
                                                                        : method.parameterTypes[i];
                    result += cppType(parameterType) + " _a" + std::to_string(i);
                }
                return result + ")";
            }

            void emitHierarchyBodies()
            {
                for (TypeId id : nominalOrder())
                {
                    const auto& type = module_.types.get(id);
                    if (type.nominalKind == NominalKind::Component)
                    {
                        if (type.destructor)
                        {
                            const auto& function = *functions_.at(type.destructor.value());
                            output_ << typeName(id) << "::" << typeName(id) << "(" << typeName(id) << "&& other) {\n";
                            for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                                output_ << "    _f" << fieldIndex << " = std::move(other._f" << fieldIndex << ");\n";
                            output_ << "    _wio_lifetime_active = std::exchange(other._wio_lifetime_active, false);\n"
                                    << "}\n";
                            output_ << typeName(id) << "& " << typeName(id) << "::operator=(" << typeName(id)
                                    << "&& other) {\n"
                                    << "    if (this == std::addressof(other)) return *this;\n"
                                    << "    if (_wio_lifetime_active) " << functionName(function.id)
                                    << "(wio::wir_backend::Place<" << typeName(id) << ">::borrow(*this));\n";
                            for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                                output_ << "    _f" << fieldIndex << " = std::move(other._f" << fieldIndex << ");\n";
                            output_ << "    _wio_lifetime_active = std::exchange(other._wio_lifetime_active, false);\n"
                                    << "    return *this;\n"
                                    << "}\n";
                            output_ << typeName(id) << "::~" << typeName(id) << "() { if (_wio_lifetime_active) "
                                    << functionName(function.id) << "(wio::wir_backend::Place<" << typeName(id)
                                    << ">::borrow(*this)); }\n";
                        }
                        continue;
                    }
                    if (type.nominalKind != NominalKind::Object && type.nominalKind != NominalKind::Interface)
                        continue;
                    for (const auto& entry : type.dispatchEntries)
                    {
                        if (!entry.implementation)
                            continue;
                        const auto& function = *functions_.at(entry.implementation.value());
                        output_ << dispatchSignature(entry, objectName(id) + "::") << " { return "
                                << receiverEntryName(function) << "(" << receiverThisArgument(function);
                        for (std::size_t i = 1; i < function.parameters.size(); ++i)
                            output_ << ", std::move(_a" << (i - 1) << ")";
                        output_ << "); }\n";
                    }
                    std::set<std::string> emittedLegacyMethods;
                    for (const MethodLayout& method : type.methods)
                    {
                        const lowered::Function* function = concreteMethod(method);
                        if (!function || method.visibility != FieldVisibility::Public)
                            continue;
                        const std::string name = legacyMethodName(method, *function);
                        if (!emittedLegacyMethods.insert(name).second)
                            continue;
                        output_ << cppType(function->returnType) << ' ' << objectName(id) << "::" << name << '(';
                        for (std::size_t index = 1; index < function->parameters.size(); ++index)
                        {
                            if (index > 1)
                                output_ << ", ";
                            output_ << cppType(function->parameters[index].type) << " _a" << (index - 1);
                        }
                        output_ << ") { ";
                        const auto& resultType = module_.types.get(function->returnType);
                        const bool callableResult =
                            resultType.kind == TypeKind::Function ||
                            (resultType.kind == TypeKind::Nullable && !resultType.arguments.empty() &&
                             module_.types.get(resultType.arguments.front()).kind == TypeKind::Function);
                        if (module_.types.get(function->returnType).kind != TypeKind::Void)
                            output_ << "return ";
                        if (callableResult)
                            output_ << "wio::wir_backend::bindOwningNativeResult(";
                        output_ << receiverEntryName(*function) << '(' << receiverThisArgument(*function);
                        for (std::size_t index = 1; index < function->parameters.size(); ++index)
                            output_ << ", std::move(_a" << (index - 1) << ')';
                        output_ << (callableResult ? ")); }\n" : "); }\n");
                    }
                    if (type.destructor)
                    {
                        const auto& function = *functions_.at(type.destructor.value());
                        output_ << objectName(id) << "::~" << objectName(id) << "() { "
                                << (nativeProxyHierarchyTypes_.contains(id) ? "if (!_wio_hosted_proxy) " : "")
                                << functionName(function.id) << "(" << cppType(function.parameters.front().type)
                                << "::raw(this)); }\n";
                    }
                    if ((type.nominalKind == NominalKind::Object || type.nominalKind == NominalKind::Interface) &&
                        (type.defaultConstructor || type.fieldInitializer))
                    {
                        const auto& function = *functions_.at(
                            (type.fieldInitializer ? type.fieldInitializer : type.defaultConstructor).value());
                        output_ << objectName(id) << "::" << objectName(id) << "() { " << functionName(function.id)
                                << "(" << cppType(function.parameters.front().type) << "::raw(this)); }\n";
                    }
                }
            }

            void emitNominalDeclarations()
            {
                for (std::size_t index = 0; index < module_.types.size(); ++index)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    const Type& type = module_.types.types()[index];
                    if (typeIsOpen(id) || type.kind != TypeKind::Named ||
                        type.nominalRepresentation != NominalRepresentation::Wio ||
                        (type.nominalKind != NominalKind::Enum && type.nominalKind != NominalKind::Flagset))
                        continue;
                    output_ << "enum class " << typeName(id) << " : " << cppType(type.enumUnderlyingType) << " {\n";
                    for (std::size_t caseIndex = 0; caseIndex < type.enumCases.size(); ++caseIndex)
                    {
                        const EnumCaseLayout& enumCase = type.enumCases[caseIndex];
                        output_ << "    " << safeIdentifier(enumCase.name) << " = static_cast<"
                                << cppType(type.enumUnderlyingType) << ">(" << enumRawLiteral(type, enumCase.rawValue)
                                << ")" << (caseIndex + 1 == type.enumCases.size() ? "\n" : ",\n");
                    }
                    output_ << "};\n";
                    if (type.nominalKind == NominalKind::Flagset)
                    {
                        const std::string name = typeName(id);
                        const std::string underlying = cppType(type.enumUnderlyingType);
                        output_ << "inline " << name << " operator|(" << name << " lhs, " << name
                                << " rhs) noexcept { return static_cast<" << name << ">(static_cast<" << underlying
                                << ">(lhs) | static_cast<" << underlying << ">(rhs)); }\n";
                        output_ << "inline " << name << " operator&(" << name << " lhs, " << name
                                << " rhs) noexcept { return static_cast<" << name << ">(static_cast<" << underlying
                                << ">(lhs) & static_cast<" << underlying << ">(rhs)); }\n";
                        output_ << "inline " << name << " operator^(" << name << " lhs, " << name
                                << " rhs) noexcept { return static_cast<" << name << ">(static_cast<" << underlying
                                << ">(lhs) ^ static_cast<" << underlying << ">(rhs)); }\n";
                        output_ << "inline " << name << " operator~(" << name
                                << " value) noexcept { return static_cast<" << name << ">(~static_cast<" << underlying
                                << ">(value)); }\n";
                    }
                }
                // Concrete native templates may contain Wio enum/flagset
                // fields, so their layout assertions need those types first.
                for (std::size_t index = 0; index < module_.types.size(); ++index)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    const Type& type = module_.types.types()[index];
                    if (typeIsOpen(id) || type.kind != TypeKind::Named ||
                        type.nominalRepresentation != NominalRepresentation::NativePod ||
                        type.nominalKind != NominalKind::Component)
                        continue;
                    const auto name = cppType(id);
                    output_ << "using " << typeName(id) << " = " << name << ";\n";
                    output_ << "static_assert(std::is_standard_layout_v<" << name
                            << "> && std::is_trivially_copyable_v<" << name
                            << ">, \"Wio native component requires a standard-layout trivially-copyable C++ type\");\n";
                    for (const auto& field : type.fields)
                        output_ << "static_assert(std::is_same_v<decltype(std::declval<" << name << ">()." << field.name
                                << "), " << cppType(field.type)
                                << ">, \"Wio native component field type mismatch\");\n";
                }
                output_ << '\n';

                for (std::size_t index = 0; index < module_.types.size(); ++index)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    const Type& type = module_.types.types()[index];
                    if (!typeIsOpen(id) && type.kind == TypeKind::Named &&
                        type.nominalRepresentation == NominalRepresentation::Wio)
                    {
                        if (type.nominalKind == NominalKind::Object || type.nominalKind == NominalKind::Interface)
                            output_ << "struct " << objectName(id) << ";\n";
                        else if (type.nominalKind == NominalKind::Component)
                            output_ << "struct " << typeName(id) << ";\n";
                    }
                }
                output_ << '\n';

                for (std::size_t index = 0; index < module_.types.size(); ++index)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(index)};
                    const Type& type = module_.types.types()[index];
                    if (typeIsOpen(id) || type.kind != TypeKind::Named ||
                        (type.nominalKind != NominalKind::Enum && type.nominalKind != NominalKind::Flagset))
                        continue;
                    const std::string valueType = cppType(id);
                    const std::string underlying = cppType(type.enumUnderlyingType);
                    output_ << "static bool _wio_enum_valid" << id.value() << "(" << valueType
                            << " value) noexcept {\n";
                    for (const EnumCaseLayout& enumCase : type.enumCases)
                        output_ << "    if (value == " << enumCaseExpression(id, enumCase) << ") return true;\n";
                    output_ << "    return false;\n}\n";
                    output_ << "static std::string _wio_enum_name" << id.value() << "(" << valueType << " value) {\n";
                    for (const EnumCaseLayout& enumCase : type.enumCases)
                        output_ << "    if (value == " << enumCaseExpression(id, enumCase) << ") return "
                                << cppString(enumCase.name) << ";\n";
                    if (type.nominalKind == NominalKind::Flagset)
                    {
                        output_ << "    const " << underlying << " raw = static_cast<" << underlying
                                << ">(value);\n"
                                   "    "
                                << underlying << " remaining = raw;\n    std::string result;\n";
                        for (const EnumCaseLayout& enumCase : type.enumCases)
                        {
                            if (enumCase.rawValue == 0)
                                continue;
                            output_
                                << "    { const " << underlying << " member = static_cast<" << underlying << ">("
                                << enumRawLiteral(type, enumCase.rawValue)
                                << "); if ((raw & member) == member) { if (!result.empty()) result += \"|\"; result += "
                                << cppString(enumCase.name) << "; remaining = static_cast<" << underlying
                                << ">(remaining & ~member); } }\n";
                        }
                        output_
                            << "    if (remaining != 0) { if (!result.empty()) result += \"|\"; result += "
                               "\"<unknown>\"; }\n"
                               "    if (result.empty()) return raw == 0 ? \"0\" : \"<unknown>\";\n    return result;\n";
                    }
                    else
                    {
                        output_ << "    return \"<unknown>\";\n";
                    }
                    output_ << "}\n";
                }
                output_ << '\n';

                for (const TypeId id : nominalOrder())
                {
                    const Type& type = module_.types.get(id);
                    const bool object =
                        type.nominalKind == NominalKind::Object || type.nominalKind == NominalKind::Interface;
                    output_ << "struct " << (object ? objectName(id) : typeName(id));
                    if (object)
                    {
                        output_ << " : virtual wio::runtime::RefCountedObject";
                        for (TypeId base : type.baseTypes)
                            output_ << ", "
                                    << (module_.types.get(base).nominalKind == NominalKind::Interface ? "virtual " : "")
                                    << objectName(base);
                    }
                    output_ << " {\n";
                    if (nativeProxyHierarchyTypes_.contains(id))
                        output_ << "    bool _wio_hosted_proxy = false;\n";
                    for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                        output_ << "    " << cppType(type.fields[fieldIndex].type) << " _f" << fieldIndex << "{}; // "
                                << safeIdentifier(type.fields[fieldIndex].name) << "\n";
                    if (!object)
                    {
                        output_ << "    bool nativeCaptureHasBorrow() const { return false";
                        for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                            output_ << " || wio::wir_backend::NativeCaptureBorrow<"
                                    << cppType(type.fields[fieldIndex].type) << ">::contains(_f" << fieldIndex << ")";
                        output_ << "; }\n";
                    }
                    if (!object && type.destructor)
                        output_ << "    bool _wio_lifetime_active = true;\n"
                                << "    " << typeName(id) << "() = default;\n"
                                << "    " << typeName(id) << "(const " << typeName(id) << "&) = default;\n"
                                << "    " << typeName(id) << "& operator=(const " << typeName(id) << "&) = default;\n";
                    if (!object && type.destructor && !type.fields.empty())
                    {
                        output_ << "    " << typeName(id) << '(';
                        for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                        {
                            if (fieldIndex)
                                output_ << ", ";
                            output_ << cppType(type.fields[fieldIndex].type) << " _a" << fieldIndex;
                        }
                        output_ << ") : ";
                        for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                        {
                            if (fieldIndex)
                                output_ << ", ";
                            output_ << "_f" << fieldIndex << "(std::move(_a" << fieldIndex << "))";
                        }
                        output_ << " {}\n";
                    }
                    if (!object && type.destructor)
                        output_ << "    " << typeName(id) << "(" << typeName(id) << "&& other);\n"
                                << "    " << typeName(id) << "& operator=(" << typeName(id) << "&& other);\n"
                                << "    ~" << typeName(id) << "();\n";
                    if (object)
                    {
                        output_ << "    static constexpr std::uint64_t TYPE_ID = " << id.value() << ";\n";
                        output_ << "    bool _WF_IsA(std::uint64_t id) const override { return ";
                        for (TypeId cast : type.castTypes)
                            output_ << "id == " << cast.value() << " || ";
                        output_ << "false; }\n    void* _WF_CastTo(std::uint64_t id) override {\n";
                        for (TypeId cast : type.castTypes)
                            output_ << "        if (id == " << cast.value() << ") return static_cast<"
                                    << objectName(cast) << "*>(this);\n";
                        output_ << "        return nullptr;\n    }\n";
                        for (const DispatchEntry& entry : type.dispatchEntries)
                            output_ << "    virtual " << dispatchSignature(entry)
                                    << (entry.implementation ? ";\n" : " = 0;\n");
                        std::set<std::string> emittedLegacyMethods;
                        for (const MethodLayout& method : type.methods)
                        {
                            const lowered::Function* function = concreteMethod(method);
                            if (!function && nativeProxyHierarchyTypes_.contains(id))
                            {
                                const auto declaration = functions_.find(method.function.value());
                                if (declaration != functions_.end() && declaration->second->isAbstract &&
                                    !functionIsOpen(*declaration->second) && !declaration->second->parameters.empty())
                                    function = declaration->second;
                            }
                            if (!function || (method.visibility != FieldVisibility::Public &&
                                              type.nominalKind != NominalKind::Interface))
                                continue;
                            const std::string name = legacyMethodName(method, *function);
                            if (!emittedLegacyMethods.insert(name).second)
                                continue;
                            output_ << "    " << (nativeProxyHierarchyTypes_.contains(id) ? "virtual " : "")
                                    << cppType(function->returnType) << ' ' << name << '(';
                            for (std::size_t parameterIndex = 1; parameterIndex < function->parameters.size();
                                 ++parameterIndex)
                            {
                                if (parameterIndex > 1)
                                    output_ << ", ";
                                output_ << cppType(function->parameters[parameterIndex].type) << " _a"
                                        << (parameterIndex - 1);
                            }
                            output_ << (function->isAbstract ? ") = 0;\n" : ");\n");
                        }
                        if (type.destructor)
                            output_ << "    ~" << objectName(id) << "() override;\n";
                        output_ << "    " << objectName(id)
                                << (type.defaultConstructor || type.fieldInitializer ? "();\n" : "() = default;\n");
                        output_ << "    explicit " << objectName(id) << "(wio::wir_backend::SkipConstructor) {}\n";
                        if (nativeProxyHierarchyTypes_.contains(id))
                        {
                            output_ << "    explicit " << objectName(id) << "(wio::wir_backend::SkipHostedConstructor)";
                            std::set<TypeId> bases(type.baseTypes.begin(), type.baseTypes.end());
                            const auto hierarchy = WirNativeObjectEmitter::hostedHierarchyTypes(module_, {id});
                            for (auto ancestor : hierarchy)
                                if (ancestor != id && module_.types.get(ancestor).nominalKind == NominalKind::Interface)
                                    bases.insert(ancestor); // Most-derived constructor owns virtual bases.
                            bool first = true;
                            for (auto base : bases)
                            {
                                output_ << (first ? " : " : ", ") << objectName(base)
                                        << "(wio::wir_backend::SkipHostedConstructor{})";
                                first = false;
                            }
                            output_ << " { _wio_hosted_proxy = true; }\n";
                        }
                        if (type.nominalValueModel == NominalValueModel::Option && type.fields.size() >= 2 &&
                            !type.arguments.empty())
                        {
                            output_ << "    explicit " << objectName(id) << '(' << cppType(type.arguments.front())
                                    << " value) : _f0(true), _f1(std::move(value)) {}\n";
                        }
                        else if (type.nominalValueModel == NominalValueModel::Result && type.fields.size() >= 3 &&
                                 !type.arguments.empty())
                        {
                            output_ << "    explicit " << objectName(id) << '(' << cppType(type.arguments.front())
                                    << " value) : _f0(true), _f1(std::move(value)) {}\n";
                            output_ << "    explicit " << objectName(id) << '(' << cppType(type.fields[2].type)
                                    << " error, wio::wir_backend::ResultFailure)"
                                       " : _f0(false), _f2(std::move(error)) {}\n";
                        }
                        else if (!type.fields.empty())
                        {
                            output_ << "    " << objectName(id) << '(';
                            for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                            {
                                if (fieldIndex)
                                    output_ << ", ";
                                output_ << cppType(type.fields[fieldIndex].type) << " v" << fieldIndex;
                            }
                            output_ << ") : ";
                            for (std::size_t fieldIndex = 0; fieldIndex < type.fields.size(); ++fieldIndex)
                            {
                                if (fieldIndex)
                                    output_ << ", ";
                                output_ << "_f" << fieldIndex << "(std::move(v" << fieldIndex << "))";
                            }
                            output_ << " {}\n";
                        }
                    }
                    output_ << "};\n";
                }
                output_ << '\n';
            }

            std::string receiverEntryName(const lowered::Function& function) const
            {
                return functionName(function.id) + (receiverPlans_.contains(function.id.value()) ? "_receiver" : "");
            }

            std::string receiverThisArgument(const lowered::Function& function) const
            {
                const std::string pointer = "static_cast<" + objectName(function.ownerType) + "*>(this)";
                return receiverPlans_.contains(function.id.value())
                           ? "wio::wir_backend::checkedObjectReceiver(" + pointer + ")"
                           : cppType(function.parameters.front().type) + "::raw(" + pointer + ")";
            }

            std::string functionSignature(const lowered::Function& function, const bool declaration,
                                          const std::string_view emittedName = {},
                                          const bool directNativeBorrow = false,
                                          const bool directReceiver = false) const
            {
                std::string signature;
                signature.reserve(48 + function.parameters.size() * 32);
                if (function.isExternal && !function.nativeBinding)
                    signature += "extern ";
                signature += cppType(function.returnType);
                signature.push_back(' ');
                signature += emittedName.empty() ? functionName(function.id) : std::string{emittedName};
                signature.push_back('(');
                for (std::size_t index = 0; index < function.parameters.size(); ++index)
                {
                    if (index)
                        signature += ", ";
                    const auto parameter = function.parameters[index].type;
                    const auto& type = module_.types.get(parameter);
                    signature += directReceiver && index == 0
                                     ? "wio::wir_backend::ObjectBorrow<" + objectName(function.ownerType) + ">"
                                 : directNativeBorrow && type.kind == TypeKind::Reference
                                     ? (type.isMutable ? "" : "const ") + cppType(type.arguments.front()) + "&"
                                     : cppType(parameter);
                    signature += " _p";
                    signature += std::to_string(index);
                }
                signature.push_back(')');
                if (declaration)
                    signature.push_back(';');
                return signature;
            }

            void emitGlobals()
            {
                for (const lowered::Global& global : module_.globals)
                {
                    if (options_.deferModuleGlobals)
                    {
                        output_ << "static constinit wio::wir_backend::ModuleGlobalCell<" << cppType(global.type)
                                << "> " << globalName(global.id) << ";\n";
                        continue;
                    }
                    output_ << (global.isConst ? "const " : "") << cppType(global.type) << ' ' << globalName(global.id);
                    if (global.initializer)
                        output_ << " = " << functionName(global.initializer) << "()";
                    else
                        output_ << "{}";
                    output_ << ";\n";
                }
                if (!module_.globals.empty())
                    output_ << '\n';
            }

            void emitGlobalLifecycle()
            {
                if (!options_.deferModuleGlobals || module_.globals.empty())
                    return;
                output_ << "static wio::wir_backend::ModuleGlobalLifetime& _wio_global_lifetime() {\n"
                           "    static wio::wir_backend::ModuleGlobalLifetime value; return value;\n}\n"
                           "static void _wio_destroy_globals() {\n    std::exception_ptr failure;\n";
                for (auto global = module_.globals.rbegin(); global != module_.globals.rend(); ++global)
                    output_ << "    try { " << globalName(global->id)
                            << ".destroy(); } catch (...) { if (!failure) failure = std::current_exception(); }\n";
                output_ << "    if (failure) std::rethrow_exception(failure);\n}\n"
                           "static void _wio_acquire_globals() {\n"
                           "    _wio_global_lifetime().acquire([] {\n";
                for (const auto& global : module_.globals)
                {
                    output_ << "        " << globalName(global.id) << ".construct([]() -> " << cppType(global.type)
                            << " { return ";
                    if (global.initializer)
                        output_ << functionName(global.initializer) << "()";
                    else
                        output_ << cppType(global.type) << "{}";
                    output_ << "; });\n";
                }
                output_ << "    }, _wio_destroy_globals);\n}\n"
                           "static void _wio_release_globals() {\n"
                           "    _wio_global_lifetime().release(_wio_destroy_globals);\n}\n";
            }

            void emitFunctionDeclarations()
            {
                for (const lowered::Function& function : module_.functions)
                    if (!functionIsOpen(function))
                    {
                        output_ << functionSignature(function, true) << '\n';
                        if (receiverPlans_.contains(function.id.value()))
                            output_ << functionSignature(function, true, receiverEntryName(function), false, true)
                                    << '\n';
                        if (WirCppStoragePlan::supportsCallScopedBorrowAbi(module_, function))
                            output_ << functionSignature(function, true, functionName(function.id) + "_borrow", true)
                                    << '\n';
                        if (!function.isExternal && !behavioralPipeline(function.id).empty())
                            output_ << functionSignature(function, true, coreFunctionName(function.id)) << '\n';
                    }
                output_ << '\n';
            }

            static bool isLinearFunction(const lowered::Function& function)
            {
                if (function.blocks.size() != 1 || !function.blocks.front().parameters.empty() ||
                    function.blocks.front().instructions.empty())
                    return false;
                const lowered::Opcode terminator = function.blocks.front().instructions.back().opcode;
                return terminator == lowered::Opcode::Return || terminator == lowered::Opcode::CoroutineComplete ||
                       terminator == lowered::Opcode::Unreachable;
            }

            void collectValueTypes(const lowered::Function& function)
            {
                std::size_t valueCapacity = function.parameters.size();
                for (const lowered::BasicBlock& block : function.blocks)
                    valueCapacity += block.parameters.size() + block.instructions.size();
                valueTypes_.clear();
                valueTypes_.reserve(valueCapacity);
                borrowedLoads_.clear();
                borrowedLoads_.reserve(valueCapacity);
                objectBorrowedLoads_.clear();
                objectBorrowedLoads_.reserve(valueCapacity);
                ownedValues_.clear();
                ownedValues_.reserve(valueCapacity);
                valueAliases_.clear();
                valueAliases_.reserve(valueCapacity / 4u + 1u);
                suppressedInstructions_.clear();
                suppressedInstructions_.reserve(valueCapacity / 4u + 1u);
                directValues_.clear();
                directValues_.reserve(valueCapacity);
                currentFunctionIsLinear_ = isLinearFunction(function);
                storagePlan_ = WirCppStoragePlan::build(module_, function);
                for (const lowered::Parameter& parameter : function.parameters)
                {
                    valueTypes_[parameter.id.value()] = parameter.type;
                    if (parameter.ownership == typed::ValueOwnership::Owned)
                        ownedValues_.insert(parameter.id.value());
                }
                for (const lowered::BasicBlock& block : function.blocks)
                {
                    for (const lowered::Parameter& parameter : block.parameters)
                    {
                        valueTypes_[parameter.id.value()] = parameter.type;
                        if (parameter.ownership == typed::ValueOwnership::Owned)
                            ownedValues_.insert(parameter.id.value());
                    }
                    for (const lowered::Instruction& instruction : block.instructions)
                    {
                        if (instruction.result)
                            valueTypes_[instruction.result.value()] = instruction.resultType;
                        if (instruction.resultOwnership == typed::ValueOwnership::Owned)
                            ownedValues_.insert(instruction.result.value());
                        if (instruction.opcode == lowered::Opcode::Load &&
                            instruction.resultOwnership == typed::ValueOwnership::Borrowed &&
                            (module_.types.get(instruction.resultType).nominalKind == NominalKind::Object ||
                             module_.types.get(instruction.resultType).nominalKind == NominalKind::Interface))
                            objectBorrowedLoads_.insert(instruction.result.value());
                        if (instruction.opcode == lowered::Opcode::Load &&
                            instruction.resultOwnership == typed::ValueOwnership::Borrowed &&
                            module_.types.get(instruction.resultType).nominalKind != NominalKind::Object &&
                            module_.types.get(instruction.resultType).nominalKind != NominalKind::Interface)
                            borrowedLoads_.insert(instruction.result.value());
                    }
                }

                collectLinearPlaceAliases(function);
                for (const auto& [copy, source] : storagePlan_.borrowedStringCopies)
                {
                    valueAliases_.emplace(copy, source);
                    valueTypes_.erase(copy);
                }
                for (const auto& block : function.blocks)
                    for (const auto& instruction : block.instructions)
                        if (instruction.result &&
                            storagePlan_.borrowedStringCopies.contains(instruction.result.value()))
                            suppressedInstructions_.insert(&instruction);

                for (const auto sum : storagePlan_.elidedConcatValues)
                {
                    valueTypes_.erase(sum);
                    ownedValues_.erase(sum);
                }
                for (const auto& block : function.blocks)
                    for (const auto& instruction : block.instructions)
                        if ((instruction.result &&
                             storagePlan_.elidedConcatValues.contains(instruction.result.value())) ||
                            ((instruction.opcode == lowered::Opcode::DropValue ||
                              instruction.opcode == lowered::Opcode::Release) &&
                             instruction.operands.size() == 1 &&
                             storagePlan_.elidedConcatValues.contains(instruction.operands[0].value())))
                            suppressedInstructions_.insert(&instruction);

                stringTransferPlan_ = WirCppStringTransferPlan::build(module_, function);
                for (const auto& [source, destination] : stringTransferPlan_.edgeDestinations)
                {
                    valueAliases_.emplace(source, destination);
                    valueTypes_.erase(source);
                    ownedValues_.erase(source);
                }

                if (currentFunctionIsLinear_)
                {
                    for (const auto& [id, type] : valueTypes_)
                    {
                        (void)type;
                        directValues_.insert(id);
                    }
                    for (const lowered::Instruction& instruction : function.blocks.front().instructions)
                        if ((instruction.opcode == lowered::Opcode::Release ||
                             instruction.opcode == lowered::Opcode::DropValue) &&
                            !instruction.operands.empty())
                            directValues_.erase(resolveValueAlias(instruction.operands.front()).value());
                }

                stringInitPlan_ = WirCppStringInitPlan::build(module_, function, storagePlan_);
                for (const auto& [source, cell] : stringInitPlan_.producerCells)
                {
                    valueTypes_.erase(source);
                    ownedValues_.erase(source);
                    // The original LocalPlace declaration is suppressed, even
                    // in linear functions. Predeclare an empty closed cell.
                    directValues_.erase(cell.value());
                }
                suppressedInstructions_.insert(stringInitPlan_.suppressedInstructions.begin(),
                                               stringInitPlan_.suppressedInstructions.end());

                scalarFormatPlan_ = WirCppScalarFormatPlan::build(module_, function);
                for (const auto& [value, storage] : scalarFormatPlan_.fragments)
                {
                    (void)storage;
                    storagePlan_.plainValues.insert(value);
                    ownedValues_.erase(value);
                    // Integer fragments are noncopyable and formatted in place.
                    // Keep both fragment kinds predeclared across CFG blocks.
                    directValues_.erase(value);
                }
            }

            void collectLinearPlaceAliases(const lowered::Function& function)
            {
                if (function.blocks.size() != 1)
                    return;

                const lowered::BasicBlock& block = function.blocks.front();
                std::unordered_map<std::uint32_t, std::vector<const lowered::Instruction*>> uses;
                std::unordered_map<const lowered::Instruction*, std::size_t> positions;
                uses.reserve(valueTypes_.size());
                positions.reserve(block.instructions.size());
                for (std::size_t index = 0; index < block.instructions.size(); ++index)
                {
                    const lowered::Instruction& instruction = block.instructions[index];
                    positions.emplace(&instruction, index);
                    for (const ValueId operandId : instruction.operands)
                        uses[operandId.value()].push_back(&instruction);
                    for (const lowered::BranchTarget& target : instruction.targets)
                        for (const ValueId argument : target.arguments)
                            uses[argument.value()].push_back(&instruction);
                    if (instruction.borrowOrigin)
                        uses[instruction.borrowOrigin.value()].push_back(&instruction);
                }

                for (const lowered::Instruction& place : block.instructions)
                {
                    if (place.opcode != lowered::Opcode::LocalPlace || !place.result)
                        continue;

                    const lowered::Instruction* initializer = nullptr;
                    const lowered::Instruction* load = nullptr;
                    std::vector<const lowered::Instruction*> cleanup;
                    bool promotable = true;
                    for (const lowered::Instruction* use : uses[place.result.value()])
                    {
                        if (use->operands.empty() || use->operands.front() != place.result)
                        {
                            promotable = false;
                            break;
                        }
                        if (use->opcode == lowered::Opcode::PlaceInit && !initializer)
                            initializer = use;
                        else if (use->opcode == lowered::Opcode::Load && !load && use->result &&
                                 use->resultOwnership != typed::ValueOwnership::Borrowed)
                            load = use;
                        else if (use->opcode == lowered::Opcode::DropPlace ||
                                 use->opcode == lowered::Opcode::ReleasePlace)
                            cleanup.push_back(use);
                        else
                        {
                            promotable = false;
                            break;
                        }
                    }

                    if (!promotable || !initializer || initializer->operands.size() != 2 || !load)
                        continue;

                    const ValueId initialValue = initializer->operands[1];
                    const auto initialUses = uses.find(initialValue.value());
                    if (initialUses == uses.end() || initialUses->second.size() != 1 ||
                        initialUses->second.front() != initializer)
                        continue;
                    const auto initialTypeId = valueTypes_.find(initialValue.value());
                    const Type* initialType =
                        initialTypeId == valueTypes_.end() ? nullptr : module_.types.tryGet(initialTypeId->second);
                    if (!initialType || requiresCleanup(*initialType) ||
                        positions.at(initializer) >= positions.at(load) ||
                        std::ranges::any_of(cleanup, [&](const lowered::Instruction* instruction)
                                            { return positions.at(instruction) <= positions.at(load); }))
                        continue;

                    valueAliases_.emplace(load->result.value(), initialValue);
                    suppressedInstructions_.insert(&place);
                    suppressedInstructions_.insert(initializer);
                    suppressedInstructions_.insert(load);
                    suppressedInstructions_.insert(cleanup.begin(), cleanup.end());
                    valueTypes_.erase(place.result.value());
                    valueTypes_.erase(load->result.value());
                }
            }

            ValueId resolveValueAlias(ValueId id) const
            {
                for (std::size_t depth = 0; depth <= valueAliases_.size(); ++depth)
                {
                    const auto alias = valueAliases_.find(id.value());
                    if (alias == valueAliases_.end())
                        break;
                    id = alias->second;
                }
                return id;
            }

            std::string valueStorageType(const std::uint32_t id, const TypeId type) const
            {
                if (const auto fragment = scalarFormatPlan_.fragments.find(id);
                    fragment != scalarFormatPlan_.fragments.end())
                    return fragment->second == WirCppScalarFormatPlan::Storage::BooleanView
                               ? "std::string_view"
                               : "wio::runtime::detail::RenderedInteger";
                if (currentReceiverPlan_ && currentReceiverPlan_->receiverValues.contains(id))
                    return "wio::wir_backend::ObjectBorrow<" + objectName(currentFunction_->ownerType) + ">";
                if (storagePlan_.scalarFieldPlaces.contains(id))
                    return placeValueType(type) + "*";
                if (storagePlan_.scalarPlaces.contains(id))
                    return "wio::wir_backend::ScalarPlace<" + placeValueType(type) + ">";
                if (storagePlan_.stringPlaces.contains(id) || storagePlan_.byteArrayPlaces.contains(id))
                    return "wio::wir_backend::InlinePlace<" + placeValueType(type) + ">";
                if (objectBorrowedLoads_.contains(id))
                    return "wio::wir_backend::ObjectBorrow<" + objectName(type) + ">";
                if (borrowedLoads_.contains(id))
                    return "std::reference_wrapper<" + cppType(type) + ">";
                return cppType(type);
            }

            std::string operand(ValueId id) const
            {
                id = resolveValueAlias(id);
                if (directValues_.contains(id.value()) || storagePlan_.plainValues.contains(id.value()))
                    return borrowedLoads_.contains(id.value()) ? "(" + valueName(id) + ".get())" : valueName(id);
                return borrowedLoads_.contains(id.value()) ? "(" + valueName(id) + "->get())"
                                                           : "(*" + valueName(id) + ")";
            }
            std::string movedOperand(const ValueId id) const
            {
                return "std::move(" + operand(id) + ")";
            }

            void emitSource(const SourceSpan& source)
            {
                if (options_.emitLineDirectives && source.hasSourceContext())
                {
                    output_ << "#line " << source.begin.line;
                    if (source.begin.file != lastSourceFile_)
                    {
                        lastSourceFile_ = source.begin.file;
                        output_ << ' ' << cppString(lastSourceFile_);
                    }
                    output_ << '\n';
                }
            }

            std::string literal(const lowered::Instruction& instruction) const
            {
                if (std::holds_alternative<typed::NullLiteral>(instruction.literal))
                {
                    const Type& result = module_.types.get(instruction.resultType);
                    if (result.kind == TypeKind::Opaque ||
                        (result.kind == TypeKind::Nullable && !result.arguments.empty() &&
                         module_.types.get(result.arguments.front()).kind == TypeKind::Opaque))
                        return "nullptr";
                    return cppType(instruction.resultType) + "{}";
                }
                if (std::holds_alternative<std::monostate>(instruction.literal))
                    return "{}";
                if (const auto* value = std::get_if<bool>(&instruction.literal))
                    return *value ? "true" : "false";
                if (const auto* value = std::get_if<std::int64_t>(&instruction.literal))
                    return std::to_string(*value);
                if (const auto* value = std::get_if<std::uint64_t>(&instruction.literal))
                    return std::to_string(*value) + "ULL";
                if (const auto* value = std::get_if<double>(&instruction.literal))
                {
                    if (*value == 0.0 && std::signbit(*value))
                        return "-0.0";
                    std::ostringstream text;
                    text << std::setprecision(17) << *value;
                    return text.str();
                }
                if (const auto* value = std::get_if<std::string>(&instruction.literal))
                {
                    const Type* resultType = module_.types.tryGet(instruction.resultType);
                    if (value->find('\0') != std::string::npos)
                    {
                        const std::string bytes = cppString(*value) + ", " + std::to_string(value->size());
                        return resultType && resultType->kind == TypeKind::Text
                                   ? "wio::runtime::Text::FromUtf8(std::string_view{" + bytes + "})"
                                   : "std::string{" + bytes + "}";
                    }
                    return resultType && resultType->kind == TypeKind::Text
                               ? "wio::runtime::Text::FromUtf8(" + cppString(*value) + ")"
                               : cppString(*value);
                }
                return "{}";
            }

            static std::string binaryOperator(const typed::BinaryOperator operation)
            {
                switch (operation)
                {
                case typed::BinaryOperator::Add:
                    return "+";
                case typed::BinaryOperator::Subtract:
                    return "-";
                case typed::BinaryOperator::Multiply:
                    return "*";
                case typed::BinaryOperator::Divide:
                    return "/";
                case typed::BinaryOperator::Remainder:
                    return "%";
                case typed::BinaryOperator::Equal:
                    return "==";
                case typed::BinaryOperator::NotEqual:
                    return "!=";
                case typed::BinaryOperator::Less:
                    return "<";
                case typed::BinaryOperator::LessEqual:
                    return "<=";
                case typed::BinaryOperator::Greater:
                    return ">";
                case typed::BinaryOperator::GreaterEqual:
                    return ">=";
                case typed::BinaryOperator::BitwiseAnd:
                    return "&";
                case typed::BinaryOperator::BitwiseOr:
                    return "|";
                case typed::BinaryOperator::BitwiseXor:
                    return "^";
                case typed::BinaryOperator::ShiftLeft:
                    return "<<";
                case typed::BinaryOperator::ShiftRight:
                    return ">>";
                }
                return "+";
            }

            bool integerType(const TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                return type &&
                       (type->kind == TypeKind::I8 || type->kind == TypeKind::I16 || type->kind == TypeKind::I32 ||
                        type->kind == TypeKind::I64 || type->kind == TypeKind::ISize || type->kind == TypeKind::U8 ||
                        type->kind == TypeKind::U16 || type->kind == TypeKind::U32 || type->kind == TypeKind::U64 ||
                        type->kind == TypeKind::USize || type->kind == TypeKind::Byte);
            }

            std::string nativeCall(const lowered::Function& callee, const lowered::Instruction& instruction) const
            {
                bool directBorrow = WirCppStoragePlan::supportsCallScopedBorrowAbi(module_, callee);
                for (std::size_t index = 0; directBorrow && index < instruction.operands.size(); ++index)
                    if (module_.types.get(callee.parameters[index].type).kind == TypeKind::Reference &&
                        !storagePlan_.stringPlaces.contains(instruction.operands[index].value()) &&
                        !storagePlan_.byteArrayPlaces.contains(instruction.operands[index].value()))
                        directBorrow = false;
                std::string arguments;
                for (std::size_t index = 0; index < instruction.operands.size(); ++index)
                {
                    if (index)
                        arguments += ", ";
                    const ValueId value = instruction.operands[index];
                    if (storagePlan_.stringPlaces.contains(value.value()) ||
                        storagePlan_.byteArrayPlaces.contains(value.value()))
                    {
                        // Closed UTF-8/byte cells can use only call-scoped
                        // leaf borrows with scalar/void results and no callbacks.
                        const TypeId parameter = callee.parameters[index].type;
                        const bool mutableBorrow = module_.types.get(parameter).isMutable;
                        arguments += directBorrow
                                         ? operand(value) + ".read()"
                                         : cppType(parameter) + (mutableBorrow ? "::borrow(" : "::borrowView(") +
                                               operand(value) + ".read())";
                    }
                    else
                        arguments += operand(value);
                }
                return functionName(callee.id) + (directBorrow ? "_borrow(" : "(") + arguments + ")";
            }

            std::string callArguments(const lowered::Instruction& instruction, const std::size_t begin = 0,
                                      const bool consume = false) const
            {
                std::string arguments;
                for (std::size_t index = begin; index < instruction.operands.size(); ++index)
                {
                    if (index != begin)
                        arguments += ", ";
                    arguments +=
                        consume && ownedValues_.contains(resolveValueAlias(instruction.operands[index]).value())
                            ? movedOperand(instruction.operands[index])
                            : operand(instruction.operands[index]);
                }
                return arguments;
            }

            std::string directMethodArguments(const lowered::Instruction& instruction) const
            {
                const Type& owner = module_.types.get(instruction.targetType);
                std::string receiver;
                if (owner.nominalKind == NominalKind::Object || owner.nominalKind == NominalKind::Interface)
                {
                    if (receiverPlans_.contains(instruction.callee.value()))
                        receiver = "wio::wir_backend::checkedObjectReceiver(static_cast<" +
                                   objectName(functions_.at(instruction.callee.value())->ownerType) +
                                   "*>(wio::wir_backend::object_ptr(" + operand(instruction.operands.front()) + ")))";
                    else
                        receiver = cppType(instruction.signatureTypes.front()) + "::raw(wio::wir_backend::object_ptr(" +
                                   operand(instruction.operands.front()) + "))";
                }
                else
                {
                    const Type& receiverValue = module_.types.get(valueType(instruction.operands.front()));
                    receiver = receiverValue.kind == TypeKind::Reference
                                   ? operand(instruction.operands.front())
                                   : cppType(instruction.signatureTypes.front()) + "::borrow(" +
                                         operand(instruction.operands.front()) + ")";
                }
                const std::string remaining = callArguments(instruction, 1, true);
                return remaining.empty() ? receiver : receiver + ", " + remaining;
            }

            TypeId valueType(const ValueId value) const
            {
                const auto found = valueTypes_.find(resolveValueAlias(value).value());
                return found == valueTypes_.end() ? TypeId{} : found->second;
            }

            std::string intrinsicExpression(const lowered::Instruction& instruction) const
            {
                if (instruction.intrinsicFamily == IntrinsicFamily::Pack)
                {
                    if (instruction.selector == "Size")
                        return "std::tuple_size_v<" + cppType(instruction.targetType) + ">";
                    if (instruction.selector == "Array")
                    {
                        if (instruction.operands.empty())
                            return cppType(instruction.resultType) + "{}";
                        const Type& receiverType = module_.types.get(valueType(instruction.operands.front()));
                        const Type& receiverValueType = receiverType.kind == TypeKind::Reference
                                                            ? module_.types.get(receiverType.arguments.front())
                                                            : receiverType;
                        if (instruction.operands.size() == 1 && receiverValueType.kind == TypeKind::PackStorage &&
                            (module_.types.get(instruction.resultType).kind != TypeKind::PackStorage ||
                             receiverValueType.arguments == module_.types.get(instruction.resultType).arguments))
                        {
                            const std::string receiver = operand(instruction.operands.front()) +
                                                         (receiverType.kind == TypeKind::Reference ? ".read()" : "");
                            std::string elements;
                            for (std::size_t index = 0; index < receiverValueType.arguments.size(); ++index)
                            {
                                if (index)
                                    elements += ", ";
                                elements += "std::get<" + std::to_string(index) + ">(" + receiver + ")";
                            }
                            return cppType(instruction.resultType) + "{" + elements + "}";
                        }
                        return cppType(instruction.resultType) + "{" + callArguments(instruction, 0, true) + "}";
                    }
                    const std::string element =
                        "std::get<" + std::to_string(instruction.projectionIndex) + ">(" +
                        operand(instruction.operands.front()) +
                        (module_.types.get(valueType(instruction.operands.front())).kind == TypeKind::Reference
                             ? ".read()"
                             : "") +
                        ")";
                    const Type& result = module_.types.get(instruction.resultType);
                    return result.kind == TypeKind::Reference
                               ? "wio::wir_backend::Place<" + placeValueType(instruction.resultType) + ">::borrow(" +
                                     element + ")"
                               : element;
                }
                if (instruction.intrinsicFamily == IntrinsicFamily::AsyncTask && instruction.selector == "Poll")
                {
                    const Type& pollType = module_.types.get(instruction.resultType);
                    const std::string poll = cppType(instruction.resultType);
                    const std::string task = operand(instruction.operands.front());
                    const TypeId statusType = pollType.fields.front().type;
                    const auto status = [&](const std::string_view name)
                    { return enumCaseExpression(statusType, *findEnumCase(statusType, name)); };
                    const std::string cancelled = status("cancelled");
                    const std::string pending = status("pending");
                    const std::string failed = status("failed");
                    const std::string ready = status("ready");
                    if (pollType.fields.size() == 2)
                    {
                        return "([&]() -> " + poll + " { if (wio::intrinsics::TaskIsCancelled(" + task + ")) return " +
                               poll + "::Create(" + cancelled + ", \"\"); if (!wio::intrinsics::TaskIsReady(" + task +
                               ")) return " + poll + "::Create(" + pending +
                               ", \"\"); if (wio::intrinsics::TaskIsFaulted(" + task + ")) return " + poll +
                               "::Create(" + failed + ", wio::runtime::AsyncFailureMessage(" + task + ")); return " +
                               poll + "::Create(" + ready + ", \"\"); }())";
                    }

                    const std::string option = cppType(pollType.fields[1].type);
                    return "([&]() -> " + poll + " { if (wio::intrinsics::TaskIsCancelled(" + task + ")) return " +
                           poll + "::Create(" + cancelled + ", " + option + "::Create(), \"\"); if " +
                           "(!wio::intrinsics::TaskIsReady(" + task + ")) return " + poll + "::Create(" + pending +
                           ", " + option + "::Create(), \"\"); if (wio::intrinsics::TaskIsFaulted(" + task +
                           ")) return " + poll + "::Create(" + failed + ", " + option +
                           "::Create(), wio::runtime::AsyncFailureMessage(" + task + ")); return " + poll +
                           "::Create(" + ready + ", " + option + "::Create(wio::intrinsics::TaskBlock(" + task +
                           ")), \"\"); }())";
                }
                if (instruction.intrinsicFamily == IntrinsicFamily::AsyncTask && instruction.selector == "Within")
                {
                    const Type& resultTask = module_.types.get(instruction.resultType);
                    const TypeId payloadType = resultTask.arguments.front();
                    const Type& payload = module_.types.get(payloadType);
                    const std::string task = operand(instruction.operands.front());
                    const std::string milliseconds = operand(instruction.operands[1]);
                    std::string timeoutValue = "false";
                    std::string completedValue = "true";
                    if (payload.nominalValueModel == NominalValueModel::Option)
                    {
                        const std::string option = cppType(payloadType);
                        timeoutValue = option + "::Create()";
                        completedValue = option + "::Create(wio::intrinsics::TaskBlock(task))";
                    }
                    return "wio::runtime::RunAsync<" + cppType(payloadType) + ">([task = " + task +
                           ", milliseconds = " + milliseconds + "]() mutable -> " + cppType(payloadType) +
                           " { if (!wio::intrinsics::TaskWaitFor(task, milliseconds)) { " +
                           "wio::intrinsics::TaskCancel(task); return " + timeoutValue + "; } return " +
                           completedValue + "; })";
                }
                if (const auto helper = wirIntrinsicHelper(instruction.intrinsicFamily, instruction.selector))
                {
                    std::vector<std::string> arguments;
                    for (const ValueId id : instruction.operands)
                    {
                        const Type& type = module_.types.get(valueType(id));
                        arguments.push_back(operand(id) + (type.kind == TypeKind::Reference ? ".read()" : ""));
                    }
                    const Type* result = module_.types.tryGet(instruction.resultType);
                    if (result && result->nominalValueModel == NominalValueModel::Option &&
                        (instruction.selector == "Get" || instruction.selector == "At"))
                    {
                        const std::string option = cppType(instruction.resultType);
                        const std::string& receiver = arguments[0];
                        const std::string& key = arguments[1];
                        if (instruction.intrinsicFamily == IntrinsicFamily::Dictionary)
                            return "([&]() -> " + option + " { auto _it = " + receiver + ".find(" + key +
                                   "); if (_it == " + receiver + ".end()) return " + option + "::Create(); return " +
                                   option + "::Create(_it->second); }())";
                        return "([&]() -> " + option + " { if (" + key + " >= " + receiver + ".size()) return " +
                               option + "::Create(); return " + option + "::Create(wio::intrinsics::Index(" + receiver +
                               ", " + key + ")); }())";
                    }
                    std::string call = "wio::intrinsics::" + *helper + "(";
                    for (std::size_t index = 0; index < arguments.size(); ++index)
                    {
                        if (index)
                            call += ", ";
                        call += arguments[index];
                    }
                    return call + ")";
                }
                const Type& target = module_.types.get(instruction.targetType);
                const std::string receiver = operand(instruction.operands.front());
                const std::string underlying = cppType(target.enumUnderlyingType);
                if (instruction.selector == "Name")
                    return "_wio_enum_name" + std::to_string(instruction.targetType.value()) + "(" + receiver + ")";
                if (instruction.selector == "Value")
                    return "static_cast<" + underlying + ">(" + receiver + ")";
                if (instruction.selector == "IsValid")
                    return "_wio_enum_valid" + std::to_string(instruction.targetType.value()) + "(" + receiver + ")";
                if (instruction.selector == "Clear")
                    return "static_cast<" + cppType(instruction.targetType) + ">(static_cast<" + underlying + ">(0))";

                const std::string mask = operand(instruction.operands[1]);
                const std::string rawReceiver = "static_cast<" + underlying + ">(" + receiver + ")";
                const std::string rawMask = "static_cast<" + underlying + ">(" + mask + ")";
                if (instruction.selector == "Has")
                    return "((" + rawReceiver + " & " + rawMask + ") == " + rawMask + ")";
                if (instruction.selector == "HasAny")
                    return "((" + rawReceiver + " & " + rawMask + ") != 0)";
                const std::string operation = instruction.selector == "With"     ? " | "
                                              : instruction.selector == "Toggle" ? " ^ "
                                                                                 : " & ~";
                return "static_cast<" + cppType(instruction.targetType) + ">(" + rawReceiver + operation + rawMask +
                       ")";
            }

            std::string resultPayload(const lowered::Instruction& instruction, const bool checked) const
            {
                const std::string source = operand(instruction.operands.front());
                if (!checked)
                    return source + "->_f1";
                std::string message = "\"Result<T> does not contain a success value.\"";
                const Type& resultType = module_.types.get(valueType(instruction.operands.front()));
                if (resultType.fields.size() > 2)
                {
                    const Type& errorType = module_.types.get(resultType.fields[2].type);
                    if (errorType.fields.size() > 3 &&
                        module_.types.get(errorType.fields[3].type).kind == TypeKind::String)
                    {
                        message = source + "->_f2._f3.empty() ? " + message + " : " + source + "->_f2._f3";
                    }
                }
                return "([&]() -> " + cppType(instruction.resultType) + " { if (!" + source +
                       "->_f0) throw wio::runtime::RuntimeException(" + message + "); "
                       "return " +
                       source + "->_f1; }())";
            }

            void assignResult(const lowered::Instruction& instruction, const std::string& expression)
            {
                if (instruction.result)
                {
                    if (const auto cell = stringInitPlan_.producerCells.find(instruction.result.value());
                        cell != stringInitPlan_.producerCells.end())
                    {
                        output_ << "                " << operand(cell->second)
                                << ".initializeFrom([&]() -> std::string { return " << expression << "; });\n";
                        return;
                    }
                    const auto forwarded = stringTransferPlan_.edgeDestinations.find(instruction.result.value());
                    const ValueId destination = forwarded == stringTransferPlan_.edgeDestinations.end()
                                                    ? instruction.result
                                                    : forwarded->second;
                    output_ << "                ";
                    if (directValues_.contains(destination.value()))
                        output_ << valueStorageType(destination.value(), instruction.resultType) << ' ';
                    output_ << valueName(destination) << " = " << expression << ";\n";
                }
                else
                    output_ << "                " << expression << ";\n";
            }

            void emitBranchAssignments(const lowered::BranchTarget& target)
            {
                const lowered::BasicBlock* destination = nullptr;
                for (const lowered::BasicBlock& block : currentFunction_->blocks)
                    if (block.id == target.block)
                        destination = &block;
                // Phi assignment is simultaneous, including self-loop swaps.
                output_ << "                {\n";
                const auto forwarded = target.arguments.size() == 1
                                           ? stringTransferPlan_.edgeDestinations.find(target.arguments[0].value())
                                           : stringTransferPlan_.edgeDestinations.end();
                const bool alreadyStored = destination && destination->parameters.size() == 1 &&
                                           forwarded != stringTransferPlan_.edgeDestinations.end() &&
                                           forwarded->second == destination->parameters[0].id;
                for (std::size_t index = 0; !alreadyStored && destination && index < target.arguments.size(); ++index)
                    output_ << "                "
                            << valueStorageType(destination->parameters[index].id.value(),
                                                destination->parameters[index].type)
                            << " _edge" << index << " = "
                            << (destination->parameters[index].ownership == typed::ValueOwnership::Owned
                                    ? movedOperand(target.arguments[index])
                                    : operand(target.arguments[index]))
                            << ";\n";
                for (std::size_t index = 0; !alreadyStored && destination && index < target.arguments.size(); ++index)
                    output_ << "                " << valueName(destination->parameters[index].id)
                            << " = std::move(_edge" << index << ");\n";
                if (storagePlan_.directControlFlow)
                    output_ << "                goto _b" << target.block.value() << ";\n";
                else
                    output_ << "                _block = " << target.block.value() << "; continue;\n";
                output_ << "                }\n";
            }

            void emitInstruction(const lowered::Instruction& instruction)
            {
                if (suppressedInstructions_.contains(&instruction))
                    return;
                emitSource(instruction.source);
                if (options_.emitComments)
                    output_ << "                // " << lowered::opcodeName(instruction.opcode) << "\n";
                switch (instruction.opcode)
                {
                case lowered::Opcode::Constant:
                    assignResult(instruction, literal(instruction));
                    break;
                case lowered::Opcode::Unary:
                    if (instruction.unaryOperator == typed::UnaryOperator::Negate &&
                        integerType(instruction.resultType))
                        assignResult(instruction, "wio::intrinsics::WrappingNeg<" + cppType(instruction.resultType) +
                                                      ">(" + operand(instruction.operands[0]) + ")");
                    else
                        assignResult(instruction,
                                     (instruction.unaryOperator == typed::UnaryOperator::Negate       ? "-"
                                      : instruction.unaryOperator == typed::UnaryOperator::LogicalNot ? "!"
                                                                                                      : "~") +
                                         operand(instruction.operands[0]));
                    break;
                case lowered::Opcode::Binary:
                    if (storagePlan_.flattenedConcatOperands.contains(instruction.result.value()))
                    {
                        std::string expression = "wio::runtime::Concat(";
                        const auto& parts = storagePlan_.flattenedConcatOperands.at(instruction.result.value());
                        for (std::size_t index = 0; index < parts.size(); ++index)
                        {
                            if (index)
                                expression += ", ";
                            expression += operand(parts[index]);
                        }

                        assignResult(instruction, expression + ")");
                    }
                    else if (instruction.binaryOperator == typed::BinaryOperator::Add &&
                             instruction.operands.size() == 2 &&
                             (module_.types.get(instruction.resultType).kind == TypeKind::String ||
                              module_.types.get(instruction.resultType).kind == TypeKind::Text))
                    {
                        const auto concatOperand = [&](const ValueId value)
                        {
                            return storagePlan_.consumedConcatOperands.contains(value.value()) ? movedOperand(value)
                                                                                               : operand(value);
                        };
                        assignResult(instruction, "(" + concatOperand(instruction.operands[0]) + " + " +
                                                      concatOperand(instruction.operands[1]) + ")");
                    }
                    else if (!instruction.operands.empty() &&
                             module_.types.get(valueType(instruction.operands.front())).kind == TypeKind::Nullable &&
                             module_.types
                                     .get(module_.types.get(valueType(instruction.operands.front())).arguments.front())
                                     .kind != TypeKind::Opaque &&
                             (instruction.binaryOperator == typed::BinaryOperator::Equal ||
                              instruction.binaryOperator == typed::BinaryOperator::NotEqual))
                    {
                        const std::string equality = "wio::wir_backend::nullable_equal(" +
                                                     operand(instruction.operands[0]) + ", " +
                                                     operand(instruction.operands[1]) + ")";
                        assignResult(instruction, instruction.binaryOperator == typed::BinaryOperator::NotEqual
                                                      ? "(!" + equality + ")"
                                                      : equality);
                    }
                    else if (integerType(instruction.resultType) &&
                             (instruction.binaryOperator == typed::BinaryOperator::Add ||
                              instruction.binaryOperator == typed::BinaryOperator::Subtract ||
                              instruction.binaryOperator == typed::BinaryOperator::Multiply ||
                              instruction.binaryOperator == typed::BinaryOperator::Divide ||
                              instruction.binaryOperator == typed::BinaryOperator::Remainder))
                    {
                        const char* helper =
                            instruction.binaryOperator == typed::BinaryOperator::Add        ? "WrappingAdd"
                            : instruction.binaryOperator == typed::BinaryOperator::Subtract ? "WrappingSub"
                            : instruction.binaryOperator == typed::BinaryOperator::Multiply ? "WrappingMul"
                            : instruction.binaryOperator == typed::BinaryOperator::Divide   ? "IntegerDivide"
                                                                                            : "IntegerRemainder";
                        assignResult(instruction, "wio::intrinsics::" + std::string(helper) + "<" +
                                                      cppType(instruction.resultType) + ">(" +
                                                      operand(instruction.operands[0]) + ", " +
                                                      operand(instruction.operands[1]) + ")");
                    }
                    else
                        assignResult(instruction, "(" + operand(instruction.operands[0]) + " " +
                                                      binaryOperator(instruction.binaryOperator) + " " +
                                                      operand(instruction.operands[1]) + ")");
                    break;
                case lowered::Opcode::RangeContains:
                    assignResult(instruction, "(" + operand(instruction.operands[1]) +
                                                  " <= " + operand(instruction.operands[0]) + " && " +
                                                  operand(instruction.operands[0]) +
                                                  (instruction.selector == "inclusive" ? " <= " : " < ") +
                                                  operand(instruction.operands[2]) + ")");
                    break;
                case lowered::Opcode::Convert:
                    assignResult(instruction, instruction.conversionKind == typed::ConversionKind::NumericFit
                                                  ? "wio::wir_backend::numeric_fit<" + cppType(instruction.resultType) +
                                                        ">(" + operand(instruction.operands[0]) + ")"
                                                  : "static_cast<" + cppType(instruction.resultType) + ">(" +
                                                        operand(instruction.operands[0]) + ")");
                    break;
                case lowered::Opcode::Call:
                case lowered::Opcode::ExtensionCall:
                    assignResult(instruction,
                                 functionName(instruction.callee) + "(" + callArguments(instruction, 0, true) + ")");
                    break;
                case lowered::Opcode::MethodCall:
                    assignResult(instruction, receiverEntryName(*functions_.at(instruction.callee.value())) + "(" +
                                                  directMethodArguments(instruction) + ")");
                    break;
                case lowered::Opcode::NativeInvoke:
                {
                    const auto found = functions_.find(instruction.callee.value());
                    assignResult(instruction, nativeCall(*found->second, instruction));
                    break;
                }
                case lowered::Opcode::FunctionReference:
                    assignResult(instruction, "&" + functionName(instruction.callee));
                    break;
                case lowered::Opcode::ClosureCreate:
                {
                    std::string captures = "[";
                    std::string environmentArguments;
                    std::string capturedValidation;
                    for (std::size_t index = 0; index < instruction.operands.size(); ++index)
                    {
                        if (index)
                            captures += ", ";
                        std::string capturedValue = operand(instruction.operands[index]);
                        if (index < instruction.captureKinds.size() &&
                            instruction.captureKinds[index] == CaptureKind::Reference)
                            output_ << "    wio::wir_backend::rejectCallbackCapture(" << capturedValue << ");\n";
                        if (index < instruction.captureKinds.size() &&
                            instruction.captureKinds[index] == CaptureKind::RetainedSelf)
                            capturedValue += ".read()";
                        captures += "_c" + std::to_string(index) + " = " + capturedValue;
                        environmentArguments += ", " + capturedValue;
                        if (index)
                            capturedValidation += ", ";
                        capturedValidation += "_c" + std::to_string(index);
                    }
                    captures += "]";
                    const Type& callable = module_.types.get(instruction.resultType);
                    std::string parameters;
                    std::string arguments;
                    for (std::size_t index = 0; index + 1 < callable.arguments.size(); ++index)
                    {
                        if (index)
                        {
                            parameters += ", ";
                            arguments += ", ";
                        }
                        parameters += cppType(callable.arguments[index]) + " _a" + std::to_string(index);
                        arguments += "_a" + std::to_string(index);
                    }
                    std::string capturedArguments;
                    const lowered::Function& body = *functions_.at(instruction.callee.value());
                    for (std::size_t index = 0; index < instruction.operands.size(); ++index)
                    {
                        if (index)
                            capturedArguments += ", ";
                        const TypeId parameterType = body.parameters[index].type;
                        const std::string capture = "_c" + std::to_string(index);
                        capturedArguments += module_.types.get(parameterType).kind == TypeKind::Reference
                                                 ? cppType(parameterType) + "::borrow(" + capture + ")"
                                                 : capture;
                    }
                    if (!capturedArguments.empty() && !arguments.empty())
                        capturedArguments += ", ";
                    assignResult(instruction, "wio::wir_backend::nativeCallableEnvironment(" +
                                                  cppType(instruction.resultType) + "(" + captures + "(" + parameters +
                                                  ") mutable { " + "wio::wir_backend::validateNativeCallableCaptures(" +
                                                  capturedValidation + "); return " + functionName(instruction.callee) +
                                                  "(" + capturedArguments + arguments + "); })" + environmentArguments +
                                                  ")");
                    break;
                }
                case lowered::Opcode::IndirectCall:
                    assignResult(instruction,
                                 operand(instruction.operands[0]) + "(" + callArguments(instruction, 1, true) + ")");
                    break;
                case lowered::Opcode::VirtualCall:
                case lowered::Opcode::InterfaceCall:
                    assignResult(instruction, "wio::wir_backend::value_base(" + operand(instruction.operands.front()) +
                                                  ")." +
                                                  dispatchName(instruction.targetType, instruction.projectionIndex) +
                                                  "(" + callArguments(instruction, 1, true) + ")");
                    break;
                case lowered::Opcode::Upcast:
                case lowered::Opcode::CheckedCast:
                {
                    const bool borrowed = module_.types.get(instruction.resultType).kind == TypeKind::Reference;
                    const std::string pointer = "wio::wir_backend::require_object_cast<" +
                                                objectName(nominalType(instruction.targetType)) + ">(" +
                                                operand(instruction.operands[0]) + ")";
                    assignResult(instruction,
                                 cppType(instruction.resultType) + (borrowed ? "::raw(" : "(") + pointer + ")");
                    break;
                }
                case lowered::Opcode::TypeTest:
                    assignResult(instruction, "(wio::wir_backend::object_cast<" +
                                                  objectName(nominalType(instruction.targetType)) + ">(" +
                                                  operand(instruction.operands[0]) + ") != nullptr)");
                    break;
                case lowered::Opcode::IdentityEqual:
                    assignResult(
                        instruction,
                        "(wio::wir_backend::object_identity(" + operand(instruction.operands[0]) +
                            (instruction.binaryOperator == typed::BinaryOperator::NotEqual ? ") != " : ") == ") +
                            "wio::wir_backend::object_identity(" + operand(instruction.operands[1]) + "))");
                    break;
                case lowered::Opcode::VariantTest:
                {
                    const std::string present = operand(instruction.operands.front()) + "->_f0";
                    const bool positive = instruction.selector == "Some" || instruction.selector == "Ok";
                    assignResult(instruction, positive ? present : "(!" + present + ")");
                    break;
                }
                case lowered::Opcode::VariantPayload:
                {
                    const Type& variant = module_.types.get(valueType(instruction.operands.front()));
                    const bool error =
                        variant.nominalValueModel == NominalValueModel::Result && instruction.selector == "Err";
                    assignResult(instruction, operand(instruction.operands.front()) + (error ? "->_f2" : "->_f1"));
                    break;
                }
                case lowered::Opcode::ArrayLength:
                    assignResult(instruction, "static_cast<" + cppType(instruction.resultType) + ">(" +
                                                  operand(instruction.operands[0]) + ".size())");
                    break;
                case lowered::Opcode::ArrayElement:
                    assignResult(instruction, operand(instruction.operands[0]) + "[" +
                                                  std::to_string(instruction.projectionIndex) + "]");
                    break;
                case lowered::Opcode::ArrayGet:
                    if (instruction.boundsCheck == lowered::BoundsCheckMode::Required)
                        assignResult(instruction, "wio::intrinsics::Index(" + operand(instruction.operands[0]) + ", " +
                                                      operand(instruction.operands[1]) + ")");
                    else
                        assignResult(instruction,
                                     operand(instruction.operands[0]) + "[" + operand(instruction.operands[1]) + "]");
                    break;
                case lowered::Opcode::ArrayCreate:
                {
                    const Type& arrayType = module_.types.get(instruction.resultType);
                    if (arrayType.staticExtent && arrayType.name != "literal")
                    {
                        assignResult(instruction,
                                     cppType(instruction.resultType) + "{" + callArguments(instruction) + "}");
                        break;
                    }
                    // Build each element exactly once. An initializer_list has
                    // const elements and introduces an extra observable copy /
                    // destruction for components with a Wio lifecycle hook.
                    std::string expression = "([&]() { " + cppType(instruction.resultType) + " _array; ";
                    expression += "_array.reserve(" + std::to_string(instruction.operands.size()) + "); ";
                    for (const ValueId value : instruction.operands)
                        expression += "_array.emplace_back(" + operand(value) + "); ";
                    expression += "return _array; }())";
                    assignResult(instruction, expression);
                    break;
                }
                case lowered::Opcode::DefaultValue:
                    assignResult(instruction, cppType(instruction.resultType) + "{" + callArguments(instruction) + "}");
                    break;
                case lowered::Opcode::DictionaryCreate:
                {
                    std::string expression = "([&]() { " + cppType(instruction.resultType) + " _dictionary; ";
                    for (std::size_t index = 0; index + 1 < instruction.operands.size(); index += 2)
                        expression += "_dictionary.emplace(" + operand(instruction.operands[index]) + ", " +
                                      operand(instruction.operands[index + 1]) + "); ";
                    expression += "return _dictionary; }())";
                    assignResult(instruction, expression);
                    break;
                }
                case lowered::Opcode::DictionaryGet:
                    assignResult(instruction,
                                 operand(instruction.operands[0]) + ".at(" + operand(instruction.operands[1]) + ")");
                    break;
                case lowered::Opcode::DictionaryPlace:
                    assignResult(instruction, "wio::wir_backend::Place<" + placeValueType(instruction.resultType) +
                                                  ">::borrow(" + "wio::wir_backend::value_base(" +
                                                  operand(instruction.operands[0]) + ").at(" +
                                                  operand(instruction.operands[1]) + "))");
                    break;
                case lowered::Opcode::Interpolate:
                {
                    if (const auto fragment = scalarFormatPlan_.fragments.find(instruction.result.value());
                        fragment != scalarFormatPlan_.fragments.end())
                    {
                        if (fragment->second == WirCppScalarFormatPlan::Storage::BooleanView)
                            assignResult(instruction, "std::string_view{" + operand(instruction.operands[0]) +
                                                          " ? \"true\" : \"false\"}");
                        else
                            output_ << "                " << valueName(instruction.result) << ".format("
                                    << operand(instruction.operands[0]) << ");\n";
                        break;
                    }
                    const std::string_view prefix =
                        instruction.stringSegments.empty() ? std::string_view{} : instruction.stringSegments.front();
                    if (instruction.resultType == module_.types.stringType() && instruction.operands.size() == 1 &&
                        instruction.stringSegments.size() == 2 && prefix.empty() &&
                        instruction.stringSegments[1].empty() &&
                        !scalarFormatPlan_.fragments.contains(instruction.operands[0].value()))
                    {
                        // Rendered integer/bool fragments are private non-string
                        // storage: their existing view append path must remain.
                        assignResult(instruction,
                                     "wio::wir_backend::format_single(" + operand(instruction.operands[0]) + ")");
                        break;
                    }
                    const bool renderedStrings =
                        (instruction.operands.size() > 1 ||
                         (instruction.operands.size() == 1 &&
                          !scalarFormatPlan_.fragments.contains(instruction.operands[0].value()))) &&
                        std::ranges::all_of(instruction.operands, [&](const ValueId value)
                                            { return module_.types.get(valueType(value)).kind == TypeKind::String; });
                    const bool singleLiteralTail =
                        !renderedStrings && instruction.resultType == module_.types.stringType() &&
                        instruction.operands.size() == 1 && instruction.stringSegments.size() == 2 &&
                        !instruction.stringSegments[1].empty() &&
                        !scalarFormatPlan_.fragments.contains(instruction.operands[0].value());
                    std::string expression = renderedStrings ? "([&]() { std::string _formatted; "
                                                             : "([&]() { std::string _formatted(" + cppString(prefix) +
                                                                   ", " + std::to_string(prefix.size()) + "); ";
                    if (renderedStrings)
                    {
                        // All user hooks have already run as ordinary WIR calls.
                        // Strings have no formatting side effects; preflight only
                        // their byte lengths, never arbitrary ToString/containers.
                        expression +=
                            "const auto _required = wio::runtime::detail::CheckedFormattedSize(_formatted.max_size()";
                        for (const auto& segment : instruction.stringSegments)
                            if (!segment.empty())
                                expression += ", std::size_t{" + std::to_string(segment.size()) + "}";
                        for (const ValueId value : instruction.operands)
                            expression += ", " + operand(value) + ".size()";
                        expression += "); if (_required > _formatted.capacity()) _formatted.reserve(_required); ";
                        if (!prefix.empty())
                            expression +=
                                "_formatted.append(" + cppString(prefix) + ", " + std::to_string(prefix.size()) + "); ";
                    }
                    for (std::size_t index = 0; index < instruction.operands.size(); ++index)
                    {
                        const ValueId value = instruction.operands[index];
                        if (const auto fragment = scalarFormatPlan_.fragments.find(value.value());
                            fragment != scalarFormatPlan_.fragments.end())
                            expression +=
                                "_formatted.append(" + operand(value) +
                                (fragment->second == WirCppScalarFormatPlan::Storage::IntegerBytes ? ".view()" : "") +
                                "); ";
                        else if (singleLiteralTail)
                            expression += "wio::wir_backend::append_formatted_literal_tail(_formatted, " +
                                          operand(value) + ", std::string_view{" +
                                          cppString(instruction.stringSegments[1]) + ", " +
                                          std::to_string(instruction.stringSegments[1].size()) + "}); ";
                        else
                            expression += "wio::wir_backend::append_formatted(_formatted, " + operand(value) + "); ";
                        if (!singleLiteralTail && index + 1 < instruction.stringSegments.size())
                        {
                            const auto& segment = instruction.stringSegments[index + 1];
                            if (!segment.empty())
                                expression += "_formatted.append(" + cppString(segment) + ", " +
                                              std::to_string(segment.size()) + "); ";
                        }
                    }
                    expression += "return _formatted; }())";
                    const Type* resultType = module_.types.tryGet(instruction.resultType);
                    assignResult(instruction, resultType && resultType->kind == TypeKind::Text
                                                  ? "wio::runtime::Text::FromUtf8(" + expression + ")"
                                                  : expression);
                    break;
                }
                case lowered::Opcode::EnumConstant:
                {
                    const EnumCaseLayout* enumCase = findEnumCase(instruction.targetType, instruction.selector);
                    assignResult(instruction, enumCaseExpression(instruction.targetType, *enumCase));
                    break;
                }
                case lowered::Opcode::IntrinsicCall:
                    if (instruction.result)
                        assignResult(instruction, intrinsicExpression(instruction));
                    else
                        output_ << "                " << intrinsicExpression(instruction) << ";\n";
                    break;
                case lowered::Opcode::IteratorCreate:
                {
                    const bool range = instruction.selector.starts_with("range.");
                    std::string args;
                    for (std::size_t index = 0; index < instruction.operands.size(); ++index)
                    {
                        if (!args.empty())
                            args += ", ";
                        const ValueId id = instruction.operands[index];
                        const Type* operandType = module_.types.tryGet(valueType(id));
                        if (!range && index == 0 && operandType && operandType->kind == TypeKind::Reference)
                            args += "wio::wir_backend::value_base(" + operand(id) + ")";
                        else
                            args += operand(id);
                    }
                    if (range)
                        args += instruction.selector == "range.inclusive" ? ", true" : ", false";
                    assignResult(instruction,
                                 cppType(instruction.resultType) + (range ? "::range(" : "::container(") + args + ")");
                    break;
                }
                case lowered::Opcode::IteratorHasNext:
                    assignResult(instruction, operand(instruction.operands.front()) + ".hasNext()");
                    break;
                case lowered::Opcode::IteratorAdvance:
                    output_ << "                " << operand(instruction.operands.front()) << ".advance();\n";
                    break;
                case lowered::Opcode::IteratorValue:
                {
                    const Type& iterator = module_.types.get(valueType(instruction.operands.front()));
                    const Type& source = module_.types.get(iterator.arguments.front());
                    std::string expression = operand(instruction.operands.front()) +
                                             (instruction.selector == "__index__" ? ".index()" : ".value()");
                    if (instruction.selector != "__value__" && instruction.selector != "__index__")
                    {
                        if (source.kind == TypeKind::Dictionary)
                            expression += "." + instruction.selector;
                        else
                        {
                            const Type& item = module_.types.get(source.arguments.front());
                            const auto field = std::ranges::find(item.fields, instruction.selector, &FieldLayout::name);
                            expression = "wio::wir_backend::value_base(" + expression + ")._f" +
                                         std::to_string(std::distance(item.fields.begin(), field));
                        }
                    }
                    const Type& result = module_.types.get(instruction.resultType);
                    if (result.kind == TypeKind::Reference)
                        expression = cppType(instruction.resultType) +
                                     (result.isMutable ? "::borrow(" : "::borrowView(") + expression + ")";
                    assignResult(instruction, expression);
                    break;
                }
                case lowered::Opcode::AnyBox:
                {
                    const Type& boxed = module_.types.get(nominalType(instruction.targetType));
                    if (boxed.nominalKind == NominalKind::Object || boxed.nominalKind == NominalKind::Interface)
                        assignResult(instruction,
                                     "wio::runtime::Any::FromObject(" + cppType(nominalType(instruction.targetType)) +
                                         "(wio::wir_backend::object_ptr(" + operand(instruction.operands[0]) + ")))");
                    else if (boxed.kind == TypeKind::Opaque)
                        assignResult(instruction,
                                     "wio::runtime::Any::FromOpaque(" + operand(instruction.operands[0]) + ")");
                    else
                        assignResult(instruction, "wio::runtime::Any::Box(" + operand(instruction.operands[0]) + ")");
                    break;
                }
                case lowered::Opcode::AnyCheckedCast:
                {
                    const Type& target = module_.types.get(nominalType(instruction.targetType));
                    if (target.nominalKind == NominalKind::Object || target.nominalKind == NominalKind::Interface)
                    {
                        const std::string cast = operand(instruction.operands[0]) + ".CastObject<" +
                                                 objectName(nominalType(instruction.targetType)) + ">()";
                        assignResult(instruction, module_.types.get(instruction.resultType).kind == TypeKind::Reference
                                                      ? cppType(instruction.resultType) + "::raw(" + cast + ".Get())"
                                                      : cast);
                    }
                    else if (target.kind == TypeKind::Opaque)
                        assignResult(instruction, operand(instruction.operands[0]) + ".AsOpaque()");
                    else
                        assignResult(instruction, operand(instruction.operands[0]) + ".AsBoxed<" +
                                                      cppType(instruction.targetType) + ">()");
                    break;
                }
                case lowered::Opcode::AnyTypeTest:
                {
                    const Type& target = module_.types.get(nominalType(instruction.targetType));
                    if (target.nominalKind == NominalKind::Object || target.nominalKind == NominalKind::Interface)
                        assignResult(instruction, operand(instruction.operands[0]) + ".CanCastObject<" +
                                                      objectName(nominalType(instruction.targetType)) + ">()");
                    else if (target.kind == TypeKind::Opaque)
                        assignResult(instruction, operand(instruction.operands[0]) + ".IsOpaque()");
                    else
                        assignResult(instruction, operand(instruction.operands[0]) + ".IsBoxed<" +
                                                      cppType(instruction.targetType) + ">()");
                    break;
                }
                case lowered::Opcode::NullableWrap:
                    if (module_.types.get(module_.types.get(instruction.resultType).arguments.front()).kind ==
                        TypeKind::Opaque)
                    {
                        assignResult(instruction,
                                     instruction.operands.empty() ? "nullptr" : operand(instruction.operands[0]));
                        break;
                    }
                    assignResult(instruction,
                                 instruction.operands.empty()
                                     ? cppType(instruction.resultType) + "{}"
                                     : cppType(instruction.resultType) + "{" + operand(instruction.operands[0]) + "}");
                    break;
                case lowered::Opcode::NullableUnwrap:
                    assignResult(instruction, module_.types.get(instruction.resultType).kind == TypeKind::Opaque
                                                  ? operand(instruction.operands.front())
                                                  : operand(instruction.operands.front()) + ".value()");
                    break;
                case lowered::Opcode::ResultIsError:
                    assignResult(instruction, "(!" + operand(instruction.operands.front()) + "->_f0)");
                    break;
                case lowered::Opcode::ResultValue:
                    assignResult(instruction, resultPayload(instruction, false));
                    break;
                case lowered::Opcode::ResultUnwrap:
                    assignResult(instruction, resultPayload(instruction, true));
                    break;
                case lowered::Opcode::ResultPropagate:
                    output_ << "                return " << cppType(instruction.targetType) << "::Create("
                            << operand(instruction.operands.front()) << "->_f2, wio::wir_backend::ResultFailure{});\n";
                    break;
                case lowered::Opcode::GlobalPlace:
                {
                    const auto& placeType = module_.types.get(instruction.resultType);
                    assignResult(instruction, "wio::wir_backend::Place<" + placeValueType(instruction.resultType) +
                                                  (placeType.isMutable ? ">::borrow(" : ">::borrowView(") +
                                                  globalName(instruction.global) +
                                                  (options_.deferModuleGlobals ? ".get()" : "") + ")");
                    break;
                }
                case lowered::Opcode::LocalPlace:
                    assignResult(instruction,
                                 valueStorageType(instruction.result.value(), instruction.resultType) + "::local()");
                    break;
                case lowered::Opcode::PlaceInit:
                case lowered::Opcode::Store:
                case lowered::Opcode::Replace:
                    if (storagePlan_.scalarFieldPlaces.contains(instruction.operands[0].value()))
                    {
                        output_ << "                *" << operand(instruction.operands[0]) << " = "
                                << operand(instruction.operands[1]) << ";\n";
                        break;
                    }
                    if (instruction.opcode != lowered::Opcode::PlaceInit &&
                        storagePlan_.localAppendSuffixes.contains(instruction.operands[1].value()))
                    {
                        // The plan proves an initialized mutable direct cell,
                        // never a view/proxy. String/Text += has no effect on
                        // allocation failure; the old post-add store was a
                        // nonthrowing move into this same initialized cell.
                        const auto& suffixes = storagePlan_.localAppendSuffixes.at(instruction.operands[1].value());
                        if (suffixes.size() == 1)
                            output_ << "                " << operand(instruction.operands[0])
                                    << ".read() += " << operand(suffixes.front()) << "; // Wio local append reuse\n";
                        else
                        {
                            output_ << "                wio::runtime::AppendConcat(" << operand(instruction.operands[0])
                                    << ".read()";
                            for (const auto suffix : suffixes)
                                output_ << ", " << operand(suffix);
                            output_ << "); // Wio transactional concat reuse\n";
                        }
                        break;
                    }
                    output_ << "                " << operand(instruction.operands[0]) << ".write("
                            << movedOperand(instruction.operands[1]) << ");\n";
                    break;
                case lowered::Opcode::Load:
                    if (storagePlan_.scalarFieldPlaces.contains(instruction.operands[0].value()))
                    {
                        assignResult(instruction, "(*" + operand(instruction.operands[0]) + ")");
                        break;
                    }
                    assignResult(instruction, objectBorrowedLoads_.contains(instruction.result.value())
                                                  ? "wio::wir_backend::ObjectBorrow<" +
                                                        objectName(instruction.resultType) + ">{" +
                                                        operand(instruction.operands[0]) + ".Get()}"
                                              : borrowedLoads_.contains(instruction.result.value())
                                                  ? "std::ref(" + operand(instruction.operands[0]) + ".read())"
                                                  : operand(instruction.operands[0]) + ".read()");
                    break;
                case lowered::Opcode::Borrow:
                    assignResult(
                        instruction,
                        operand(instruction.operands[0]) +
                            (module_.types.get(instruction.resultType).kind == TypeKind::Reference &&
                                     !module_.types.get(instruction.resultType).isMutable &&
                                     module_.types.get(valueType(instruction.operands[0])).kind == TypeKind::Reference
                                 ? ".asView()"
                                 : ""));
                    break;
                case lowered::Opcode::FieldPlace:
                {
                    const TypeId owner = instruction.targetType ? instruction.targetType
                                                                : nominalType(valueType(instruction.operands[0]));
                    const Type& layout = module_.types.get(owner);
                    const bool object =
                        layout.nominalKind == NominalKind::Object || layout.nominalKind == NominalKind::Interface;
                    const std::string base = "wio::wir_backend::value_base(" + operand(instruction.operands[0]) + ")";
                    const std::string field = layout.nominalRepresentation == NominalRepresentation::NativePod
                                                  ? instruction.selector
                                                  : "_f" + std::to_string(instruction.projectionIndex);
                    const auto access =
                        (object ? "static_cast<" + objectName(owner) + "&>(" + base + ")" : base) + "." + field;
                    assignResult(instruction, storagePlan_.scalarFieldPlaces.contains(instruction.result.value())
                                                  ? "std::addressof(" + access + ")"
                                                  : "wio::wir_backend::Place<" +
                                                        placeValueType(instruction.resultType) + ">::borrow(" + access +
                                                        ")");
                    break;
                }
                case lowered::Opcode::ArrayPlace:
                {
                    const std::string base = "wio::wir_backend::value_base(" + operand(instruction.operands[0]) + ")";
                    const std::string index = operand(instruction.operands[1]);
                    const Type& elementType =
                        module_.types.get(module_.types.get(instruction.resultType).arguments.front());
                    const Type& arrayType = module_.types.get(nominalType(valueType(instruction.operands[0])));
                    const bool bitProxy = elementType.kind == TypeKind::Bool && !arrayType.staticExtent;
                    assignResult(instruction, "wio::wir_backend::Place<" + placeValueType(instruction.resultType) +
                                                  (bitProxy ? ">::borrowProxy(" : ">::borrow(") +
                                                  (instruction.boundsCheck == lowered::BoundsCheckMode::Required
                                                       ? "wio::intrinsics::Index(" + base + ", " + index + ")"
                                                       : base + "[" + index + "]") +
                                                  ")");
                    break;
                }
                case lowered::Opcode::ConstructComponent:
                {
                    const Type& constructedType = module_.types.get(instruction.resultType);
                    const bool initializesFields = static_cast<bool>(constructedType.fieldInitializer);
                    if (instruction.callee || (initializesFields && instruction.operands.empty()))
                    {
                        std::string expression = "([&]() { " + cppType(instruction.resultType) + " instance{}; ";
                        if (initializesFields)
                        {
                            const auto& initializer = *functions_.at(constructedType.fieldInitializer.value());
                            expression += functionName(constructedType.fieldInitializer) + "(" +
                                          cppType(initializer.parameters.front().type) + "::borrow(instance)); ";
                        }
                        if (instruction.callee)
                        {
                            const auto& constructor = *functions_.at(instruction.callee.value());
                            if (!initializesFields || constructor.parameters.size() > 1)
                            {
                                expression += functionName(instruction.callee) + "(" +
                                              cppType(constructor.parameters.front().type) + "::borrow(instance)";
                                if (!instruction.operands.empty())
                                    expression += ", " + callArguments(instruction, 0, true);
                                expression += "); ";
                            }
                        }
                        assignResult(instruction, expression + "return instance; }())");
                    }
                    else if (constructedType.nominalRepresentation == NominalRepresentation::NativePod &&
                             !instruction.operands.empty())
                    {
                        // Native field names are the binding contract. Wio's
                        // declaration order need not match C++ padding/order.
                        std::string expression = "([&]() { " + cppType(instruction.resultType) + " instance{}; ";
                        for (std::size_t index = 0; index < instruction.operands.size(); ++index)
                        {
                            const auto value = instruction.operands[index];
                            expression += "instance." + constructedType.fields.at(index).name + " = " +
                                          (ownedValues_.contains(resolveValueAlias(value).value()) ? movedOperand(value)
                                                                                                   : operand(value)) +
                                          "; ";
                        }
                        assignResult(instruction, expression + "return instance; }())");
                    }
                    else
                        assignResult(instruction,
                                     cppType(instruction.resultType) + "{" + callArguments(instruction, 0, true) + "}");
                    break;
                }
                case lowered::Opcode::ConstructObject:
                    if (instruction.callee)
                    {
                        const Type& constructedType = module_.types.get(instruction.resultType);
                        const auto& constructor = *functions_.at(instruction.callee.value());
                        std::string expression = "([&]() { auto instance = " + cppType(instruction.resultType) +
                                                 "::Create(wio::wir_backend::SkipConstructor{}); ";
                        if (constructedType.fieldInitializer)
                        {
                            const auto& initializer = *functions_.at(constructedType.fieldInitializer.value());
                            expression += functionName(constructedType.fieldInitializer) + "(" +
                                          cppType(initializer.parameters.front().type) + "::borrow(instance)); ";
                        }
                        if (!constructedType.fieldInitializer || constructor.parameters.size() > 1)
                        {
                            expression += functionName(instruction.callee) + "(" +
                                          cppType(constructor.parameters.front().type) + "::borrow(instance)";
                            if (!instruction.operands.empty())
                                expression += ", " + callArguments(instruction, 0, true);
                            expression += "); ";
                        }
                        assignResult(instruction, expression + "return instance; }())");
                    }
                    else
                        assignResult(instruction, cppType(instruction.resultType) + "::Create(" +
                                                      callArguments(instruction, 0, true) + ")");
                    break;
                case lowered::Opcode::Retain:
                case lowered::Opcode::CopyValue:
                    assignResult(instruction, operand(instruction.operands[0]));
                    break;
                case lowered::Opcode::MoveValue:
                    assignResult(instruction,
                                 module_.types.get(valueType(instruction.operands[0])).kind == TypeKind::Reference
                                     ? operand(instruction.operands[0]) + ".take()"
                                     : movedOperand(instruction.operands[0]));
                    break;
                case lowered::Opcode::Release:
                case lowered::Opcode::DropValue:
                    if (const auto fragment = scalarFormatPlan_.fragments.find(instruction.operands[0].value());
                        fragment != scalarFormatPlan_.fragments.end())
                    {
                        output_ << "                " << valueName(instruction.operands[0])
                                << (fragment->second == WirCppScalarFormatPlan::Storage::IntegerBytes ? ".clear();\n"
                                                                                                      : " = {};\n");
                        break;
                    }
                    output_ << "                " << valueName(resolveValueAlias(instruction.operands[0]))
                            << ".reset();\n";
                    break;
                case lowered::Opcode::ReleasePlace:
                case lowered::Opcode::DropPlace:
                    output_ << "                " << operand(instruction.operands[0]) << ".clear();\n";
                    break;
                case lowered::Opcode::Return:
                    if (instruction.operands.empty())
                        output_ << "                return;\n";
                    else
                        output_ << "                return " << movedOperand(instruction.operands[0]) << ";\n";
                    break;
                case lowered::Opcode::CancellationCheck:
                    output_ << "                co_await wio::wir_backend::CancellationCheckpoint{};\n";
                    break;
                case lowered::Opcode::CoroutineSuspend:
                {
                    const auto& state = currentFunction_->coroutine->states.at(instruction.projectionIndex);
                    if (instruction.asyncOperation == AsyncOperation::SwitchExecutor)
                    {
                        const std::string awaiter =
                            instruction.asyncExecutor == AsyncExecutorKind::Main
                                ? "wio::runtime::AsyncMainAwaiter{}"
                                : "wio::wir_backend::SwitchExecutor{wio::wir_backend::Executor::" +
                                      std::string(instruction.asyncExecutor == AsyncExecutorKind::Blocking ? "Blocking"
                                                  : instruction.asyncExecutor == AsyncExecutorKind::Io     ? "Io"
                                                                                                           : "Worker") +
                                      "}";
                        output_ << "                co_await " << awaiter << ";\n";
                    }
                    else
                    {
                        output_ << "                ";
                        if (state.resumedValue)
                            output_ << "_resume" << state.index << ".emplace(";
                        output_ << "co_await " << operand(instruction.operands.front());
                        if (state.resumedValue)
                            output_ << ')';
                        output_ << ";\n";
                    }
                    output_ << "                co_await wio::wir_backend::CancellationCheckpoint{};\n";
                    emitBranchAssignments(instruction.targets.front());
                    break;
                }
                case lowered::Opcode::CoroutineResume:
                    assignResult(instruction, "std::move(*_resume" + std::to_string(instruction.projectionIndex) + ")");
                    output_ << "                _resume" << instruction.projectionIndex << ".reset();\n";
                    break;
                case lowered::Opcode::CoroutineComplete:
                    output_ << "                co_return";
                    if (!instruction.operands.empty())
                        output_ << ' ' << movedOperand(instruction.operands.front());
                    output_ << ";\n";
                    break;
                case lowered::Opcode::Jump:
                    emitBranchAssignments(instruction.targets.front());
                    break;
                case lowered::Opcode::CondJump:
                    output_ << "                if (" << operand(instruction.operands[0]) << ") {\n";
                    emitBranchAssignments(instruction.targets[0]);
                    output_ << "                } else {\n";
                    emitBranchAssignments(instruction.targets[1]);
                    output_ << "                }\n";
                    break;
                case lowered::Opcode::Unreachable:
                    output_ << "                throw std::logic_error(\"unreachable Wio block executed\");\n";
                    break;
                default:
                    break;
                }
            }

            std::string forwardedParameters(const lowered::Function& function) const
            {
                std::string arguments;
                for (std::size_t index = 0; index < function.parameters.size(); ++index)
                {
                    if (index)
                        arguments += ", ";
                    arguments += "std::move(_p" + std::to_string(index) + ")";
                }
                return arguments;
            }

            std::string processorHookCall(const AttributeProcessorDescriptor& processor, const std::size_t index,
                                          const std::string_view argument = {}) const
            {
                const auto& hook = *functions_.at(processor.hookFunction.value());
                std::string arguments =
                    cppType(hook.parameters.front().type) + "::raw(_wio_processor_" + std::to_string(index) + ".Get())";
                if (!argument.empty())
                    arguments += ", " + std::string{argument};
                return functionName(processor.hookFunction) + "(" + arguments + ")";
            }

            void emitProcessorInstances(const std::vector<const AttributeProcessorDescriptor*>& processors)
            {
                for (std::size_t index = 0; index < processors.size(); ++index)
                {
                    output_ << "    auto _wio_processor_" << index << " = " << cppType(processors[index]->processorType)
                            << "::Create();\n";
                    if (processors[index]->phase == AttributeProcessorPhase::Finally)
                        output_ << "    bool _wio_processor_finalized_" << index << " = false;\n";
                }
            }

            std::string preProcessorArgument(const AttributeProcessorDescriptor& processor) const
            {
                if (processor.hookMode.starts_with("receiver_any"))
                    return "wio::runtime::Any::FromObject(_p0.read())";
                if (processor.hookMode.starts_with("receiver_typed"))
                    return cppType(processor.valueType) + "::borrowView(_p0.read())";
                return {};
            }

            void emitPreProcessors(const std::vector<const AttributeProcessorDescriptor*>& processors,
                                   const std::string_view indent, const bool coroutine)
            {
                for (std::size_t index = 0; index < processors.size(); ++index)
                {
                    const auto& processor = *processors[index];
                    if (processor.phase != AttributeProcessorPhase::Pre)
                        continue;
                    const std::string invocation = processorHookCall(processor, index, preProcessorArgument(processor));
                    output_ << indent;
                    if (processor.hookMode.ends_with("_guard"))
                        output_ << "if (!(" << invocation << ")) " << (coroutine ? "co_return" : "return") << ";\n";
                    else
                        output_ << invocation << ";\n";
                }
            }

            void emitPostProcessors(const std::vector<const AttributeProcessorDescriptor*>& processors,
                                    const std::string_view indent, const std::string_view result)
            {
                for (std::size_t offset = processors.size(); offset > 0; --offset)
                {
                    const std::size_t index = offset - 1;
                    const auto& processor = *processors[index];
                    if (processor.phase != AttributeProcessorPhase::Post)
                        continue;
                    output_ << indent
                            << processorHookCall(processor, index,
                                                 processor.hookMode == "result" ? result : std::string_view{})
                            << ";\n";
                }
            }

            void emitFinallyProcessors(const std::vector<const AttributeProcessorDescriptor*>& processors,
                                       const std::string_view indent, const bool succeeded)
            {
                for (std::size_t offset = processors.size(); offset > 0; --offset)
                {
                    const std::size_t index = offset - 1;
                    const auto& processor = *processors[index];
                    if (processor.phase != AttributeProcessorPhase::Finally)
                        continue;
                    const std::string argument =
                        processor.hookMode == "outcome_bool" ? (succeeded ? "true" : "false") : std::string{};
                    output_ << indent << "if (!_wio_processor_finalized_" << index << ") {\n"
                            << indent << "    _wio_processor_finalized_" << index << " = true;\n"
                            << indent << "    " << processorHookCall(processor, index, argument) << ";\n"
                            << indent << "}\n";
                }
            }

            void emitRawFunction(const lowered::Function& function, const std::string_view emittedName,
                                 const bool directReceiver = false)
            {
                currentFunction_ = &function;
                currentReceiverPlan_ = directReceiver ? &receiverPlans_.at(function.id.value()) : nullptr;
                collectValueTypes(function);
                output_ << functionSignature(function, false, emittedName, false, directReceiver) << " {\n";
                if (function.coroutine && function.coroutine->retainedReceiver)
                {
                    output_ << "    auto _selfGuard = " << cppType(function.ownerType) << "(_p0.Get());\n";
                    output_ << "    _p0 = " << cppType(function.parameters.front().type)
                            << "::raw(_selfGuard.Get());\n";
                }
                if (function.coroutine)
                    for (const auto& state : function.coroutine->states)
                        if (state.resumedValue)
                            output_ << "    std::optional<" << cppType(state.resultType) << "> _resume" << state.index
                                    << ";\n";
                std::vector<std::pair<std::uint32_t, TypeId>> values(valueTypes_.begin(), valueTypes_.end());
                std::ranges::sort(values, {}, &std::pair<std::uint32_t, TypeId>::first);
                for (const auto& [id, type] : values)
                {
                    if (directValues_.contains(id))
                        continue;
                    if (storagePlan_.plainValues.contains(id))
                        output_ << "    " << valueStorageType(id, type) << " _v" << id << "{};\n";
                    else
                        output_ << "    std::optional<" << valueStorageType(id, type) << "> _v" << id << ";\n";
                }
                for (std::size_t index = 0; index < function.parameters.size(); ++index)
                {
                    output_ << "    ";
                    if (directValues_.contains(function.parameters[index].id.value()))
                        output_ << (directReceiver ? valueStorageType(function.parameters[index].id.value(),
                                                                      function.parameters[index].type)
                                                   : cppType(function.parameters[index].type))
                                << ' ';
                    output_ << valueName(function.parameters[index].id) << " = std::move(_p" << index << ");\n";
                }

                if (currentFunctionIsLinear_)
                {
                    currentBlock_ = &function.blocks.front();
                    for (const lowered::Instruction& instruction : currentBlock_->instructions)
                        emitInstruction(instruction);
                    output_ << "}\n\n";
                    return;
                }

                if (storagePlan_.directControlFlow)
                    output_ << "    goto _b" << function.blocks.front().id.value() << ";\n";
                else
                    output_ << "    std::uint32_t _block = " << function.blocks.front().id.value()
                            << ";\n"
                               "    for (;;) {\n        switch (_block) {\n";
                for (const lowered::BasicBlock& block : function.blocks)
                {
                    currentBlock_ = &block;
                    if (storagePlan_.directControlFlow)
                        output_ << "    _b" << block.id.value() << ": {\n";
                    else
                        output_ << "        case " << block.id.value() << ": {\n";
                    for (const lowered::Instruction& instruction : block.instructions)
                        emitInstruction(instruction);
                    output_ << "                throw std::logic_error(\"Wio block has no terminator\");\n"
                               "        }\n";
                }
                if (storagePlan_.directControlFlow)
                    output_ << "}\n\n";
                else
                    output_ << "        default: throw std::logic_error(\"invalid Wio block id\");\n"
                               "        }\n    }\n}\n\n";
            }

            void emitAsyncBehavioralFunction(const lowered::Function& function,
                                             const std::vector<const AttributeProcessorDescriptor*>& processors)
            {
                const Type& taskType = module_.types.get(function.returnType);
                const TypeId resultType = taskType.arguments.front();
                const bool returnsValue = module_.types.get(resultType).kind != TypeKind::Void;
                output_ << functionSignature(function, false) << " {\n";
                emitProcessorInstances(processors);
                output_ << "    try {\n";
                emitPreProcessors(processors, "        ", true);
                if (returnsValue)
                    output_ << "        auto _wio_behavior_result = co_await " << coreFunctionName(function.id) << "("
                            << forwardedParameters(function) << ");\n";
                else
                    output_ << "        co_await " << coreFunctionName(function.id) << "("
                            << forwardedParameters(function) << ");\n";
                emitPostProcessors(processors, "        ", "_wio_behavior_result");
                emitFinallyProcessors(processors, "        ", true);
                output_ << "        co_return" << (returnsValue ? " std::move(_wio_behavior_result)" : "")
                        << ";\n"
                           "    } catch (...) {\n";
                emitFinallyProcessors(processors, "        ", false);
                output_ << "        throw;\n    }\n}\n\n";
            }

            void emitSyncBehavioralFunction(const lowered::Function& function,
                                            const std::vector<const AttributeProcessorDescriptor*>& processors)
            {
                const bool returnsValue = module_.types.get(function.returnType).kind != TypeKind::Void;
                output_ << functionSignature(function, false) << " {\n";
                emitProcessorInstances(processors);
                output_ << "    auto _wio_behavior_core = [&]()";
                if (returnsValue)
                    output_ << " -> " << cppType(function.returnType);
                output_ << " {\n        try {\n";
                emitPreProcessors(processors, "            ", false);
                if (returnsValue)
                    output_ << "            auto _wio_behavior_result = " << coreFunctionName(function.id) << "("
                            << forwardedParameters(function) << ");\n";
                else
                    output_ << "            " << coreFunctionName(function.id) << "(" << forwardedParameters(function)
                            << ");\n";
                emitPostProcessors(processors, "            ", "_wio_behavior_result");
                emitFinallyProcessors(processors, "            ", true);
                output_ << "            return" << (returnsValue ? " std::move(_wio_behavior_result)" : "")
                        << ";\n"
                           "        } catch (...) {\n";
                emitFinallyProcessors(processors, "            ", false);
                output_ << "            throw;\n        }\n    };\n";

                std::string next = "_wio_behavior_core";
                std::size_t aroundIndex = 0;
                for (std::size_t offset = processors.size(); offset > 0; --offset)
                {
                    const std::size_t processorIndex = offset - 1;
                    const auto& processor = *processors[processorIndex];
                    if (processor.phase != AttributeProcessorPhase::Around)
                        continue;
                    const std::string wrapper = "_wio_around_" + std::to_string(aroundIndex);
                    const std::string state = "_wio_proceed_state_" + std::to_string(aroundIndex);
                    const std::string guard = "_wio_proceed_guard_" + std::to_string(aroundIndex);
                    output_ << "    auto " << wrapper << " = [&]()";
                    if (returnsValue)
                        output_ << " -> " << cppType(function.returnType);
                    output_ << " {\n"
                            << "        auto " << state << " = std::make_shared<std::pair<bool, bool>>(true, false);\n"
                            << "        auto " << guard << " = std::shared_ptr<void>(nullptr, [" << state
                            << "](void*) { " << state
                            << "->first = false; });\n"
                               "        try {\n"
                            << "            ";
                    if (returnsValue)
                        output_ << "return ";
                    output_ << processorHookCall(
                                   processor, processorIndex,
                                   "std::function<" + cppType(function.returnType) + "()>([&, " + state + "]()" +
                                       (returnsValue ? " -> " + cppType(function.returnType) : "") + " { if (!" +
                                       state +
                                       "->first) throw wio::runtime::RuntimeException(\"Attribute Proceed escaped "
                                       "its Around invocation.\"); if (" +
                                       state +
                                       "->second) throw wio::runtime::RuntimeException(\"Attribute Proceed may be "
                                       "invoked at most once.\"); " +
                                       state + "->second = true; " + (returnsValue ? "return " : "") + next + "(); })")
                            << ";\n"
                               "        } catch (...) {\n"
                            << "            " << state
                            << "->first = false;\n"
                               "            throw;\n"
                               "        }\n"
                            << "        " << state
                            << "->first = false;\n"
                               "    };\n";
                    next = wrapper;
                    ++aroundIndex;
                }
                output_ << "    " << (returnsValue ? "return " : "") << next << "();\n}\n\n";
            }

            void emitBehavioralFunction(const lowered::Function& function)
            {
                const auto processors = behavioralPipeline(function.id);
                emitRawFunction(function, coreFunctionName(function.id));
                if (function.isAsync)
                    emitAsyncBehavioralFunction(function, processors);
                else
                    emitSyncBehavioralFunction(function, processors);
            }

            void emitNativeExceptionCatch(const NativeBinding& binding)
            {
                if (binding.exceptionBoundary == NativeExceptionBoundary::None)
                    return;
                output_ << " } catch (const wio::wir_backend::abi::Error&) { throw; } "
                           "catch (const wio::runtime::RuntimeException&) { throw; } catch (const "
                           "std::exception& _error) { throw wio::runtime::RuntimeException("
                        << cppString("Native call '" + binding.symbol + "' failed: ")
                        << " + std::string(_error.what())); } catch (...) { throw "
                           "wio::runtime::RuntimeException("
                        << cppString("Native call '" + binding.symbol + "' failed with an unknown exception") << "); }";
            }

            void emitFunctions()
            {
                for (const lowered::Function& function : module_.functions)
                {
                    if (functionIsOpen(function))
                        continue;
                    if (function.isExternal)
                    {
                        if (function.nativeBinding)
                        {
                            SourceSpan nativeSource = function.source;
                            if (nativeSource.begin.line > 1)
                                --nativeSource.begin.line;
                            emitSource(nativeSource);
                            const bool directNativeBorrow =
                                WirCppStoragePlan::supportsCallScopedBorrowAbi(module_, function);
                            output_ << functionSignature(function, false,
                                                         directNativeBorrow ? functionName(function.id) + "_borrow"
                                                                            : std::string{},
                                                         directNativeBorrow)
                                    << " {\n  ";
                            if (!runtimeAsyncBinding(function) &&
                                std::ranges::any_of(function.parameters, [&](const auto& p)
                                                    { return module_.types.get(p.type).kind == TypeKind::Function; }))
                                output_ << "wio::wir_backend::NativeCallScope _nativeScope;\n    ";
                            // Wrapper parameters are ordinary variables rather than SSA
                            // optionals, so emit the ABI adaptation directly here.
                            std::string arguments;
                            std::vector<std::string> nativeArguments;
                            for (std::size_t index = 0; index < function.parameters.size(); ++index)
                            {
                                if (index)
                                    arguments += ", ";
                                const bool methodReceiver = function.isMethod && index == 0;
                                const std::size_t bindingIndex = function.isMethod && index > 0 ? index - 1 : index;
                                const NativeAbiValue* binding =
                                    !methodReceiver && bindingIndex < function.nativeBinding->parameters.size()
                                        ? &function.nativeBinding->parameters[bindingIndex]
                                        : nullptr;
                                const NativePassingMode passing =
                                    methodReceiver
                                        ? (function.nativeBinding->receiver == NativeReceiverKind::ConstReference
                                               ? NativePassingMode::Borrow
                                               : NativePassingMode::BorrowMut)
                                    : binding ? binding->passing
                                              : NativePassingMode::Value;
                                std::string argument =
                                    (passing == NativePassingMode::Borrow || passing == NativePassingMode::BorrowMut)
                                        ? std::string(passing == NativePassingMode::Borrow ? "std::as_const(" : "") +
                                              "_p" + std::to_string(index) + (directNativeBorrow ? "" : ".read()") +
                                              (passing == NativePassingMode::Borrow ? ")" : "")
                                    : passing == NativePassingMode::Consume
                                        ? "std::move(_p" + std::to_string(index) + ")"
                                        : "_p" + std::to_string(index);
                                if (index == 0 && function.nativeBinding->receiver != NativeReceiverKind::None)
                                {
                                    const Type* owner = module_.types.tryGet(function.ownerType);
                                    if (!owner && function.name.starts_with("$format.native-method.") &&
                                        !function.parameters.empty())
                                    {
                                        owner = module_.types.tryGet(function.parameters[0].type);
                                    }
                                    if (owner && (owner->nominalKind == NominalKind::Object ||
                                                  owner->nominalKind == NominalKind::Interface))
                                        argument = "wio::wir_backend::object_ptr(_p0)";
                                    else
                                        argument =
                                            function.nativeBinding->receiver == NativeReceiverKind::ConstReference
                                                ? "std::addressof(std::as_const(_p0.read()))"
                                                : "std::addressof(_p0.read())";
                                }
                                if (binding && binding->marshalling == NativeMarshallingKind::Utf8String &&
                                    binding->passing == NativePassingMode::Value &&
                                    function.nativeBinding->thunkKind != NativeThunkKind::TemplateSpecialization)
                                    argument = "wio::intrinsics::NativeStringArg(" + argument + ")";
                                if (module_.types.get(function.parameters[index].type).kind == TypeKind::Function &&
                                    !runtimeAsyncBinding(function) && binding)
                                {
                                    argument =
                                        "_nativeScope.callback(" + argument + ", " +
                                        (binding->callbackLifetime == NativeCallbackLifetime::Retained ? "true"
                                                                                                       : "false") +
                                        ", " +
                                        (binding->callbackThread == NativeCallbackThread::Any ? "true" : "false") + ")";
                                }
                                nativeArguments.push_back(argument);
                                arguments += argument;
                            }
                            std::string symbol = function.nativeBinding->symbol;
                            if (function.nativeBinding->explicitTemplateArguments &&
                                !function.nativeBinding->templateArguments.empty())
                            {
                                symbol += '<';
                                for (std::size_t i = 0; i < function.nativeBinding->templateArguments.size(); ++i)
                                {
                                    if (i)
                                        symbol += ", ";
                                    const auto id = function.nativeBinding->templateArguments[i];
                                    const auto& argument = module_.types.get(id);
                                    symbol += argument.kind == TypeKind::ConstValue ? argument.name : cppType(id);
                                }
                                symbol += '>';
                            }
                            std::string call = symbol + "(" + arguments + ")";
                            if (function.nativeBinding->receiver != NativeReceiverKind::None &&
                                !nativeArguments.empty())
                            {
                                std::string lambdaParameters;
                                std::string referenceArguments;
                                std::string pointerArguments;
                                std::string invokeArguments;
                                for (std::size_t index = 0; index < nativeArguments.size(); ++index)
                                {
                                    if (index)
                                    {
                                        lambdaParameters += ", ";
                                        referenceArguments += ", ";
                                        pointerArguments += ", ";
                                        invokeArguments += ", ";
                                    }
                                    const std::string parameter = "_wio_native_arg" + std::to_string(index);
                                    lambdaParameters += "auto&& " + parameter;
                                    const std::string forwarded =
                                        "std::forward<decltype(" + parameter + ")>(" + parameter + ")";
                                    referenceArguments += index == 0 ? "*" + parameter : forwarded;
                                    pointerArguments += forwarded;
                                    invokeArguments += nativeArguments[index];
                                }
                                const std::string referenceCall = symbol + "(" + referenceArguments + ")";
                                const std::string pointerCall = symbol + "(" + pointerArguments + ")";
                                call = "([&](" + lambdaParameters + ") -> " + cppType(function.returnType) +
                                       " { if constexpr (requires { " + referenceCall + "; }) { return " +
                                       referenceCall + "; } else { return " + pointerCall + "; } })(" +
                                       invokeArguments + ")";
                            }
                            const auto& returnType = module_.types.get(function.returnType);
                            if (returnType.kind == TypeKind::Reference)
                            {
                                std::string checks;
                                for (std::size_t index = 0; index < function.parameters.size(); ++index)
                                {
                                    const auto& parameter = module_.types.get(function.parameters[index].type);
                                    if (parameter.kind == TypeKind::Reference &&
                                        parameter.arguments == returnType.arguments &&
                                        (!returnType.isMutable || parameter.isMutable))
                                        checks +=
                                            "if (_p" + std::to_string(index) + ".hasStorageCell()" +
                                            (returnType.isMutable ? " && _p" + std::to_string(index) + ".canRebind()"
                                                                  : "") +
                                            " && std::addressof(_borrowed) == std::addressof(_p" +
                                            std::to_string(index) + ".read())) return _p" + std::to_string(index) +
                                            (returnType.isMutable ? "; " : ".asView(); ");
                                }
                                call = "([&]() -> " + cppType(function.returnType) + " { auto&& _borrowed = " + call +
                                       "; " + checks +
                                       "throw wio::runtime::RuntimeException(\"Native borrowed result must alias a "
                                       "compatible caller reference\"); }())";
                            }
                            if (function.nativeBinding->exceptionBoundary != NativeExceptionBoundary::None)
                                output_ << "try { ";
                            output_ << "return " << call << ';';
                            emitNativeExceptionCatch(*function.nativeBinding);
                            output_ << "\n}\n\n";
                            if (directNativeBorrow)
                            {
                                // Keep the ordinary Place ABI for function values,
                                // exports and unproven callers. Only the private
                                // leaf entry avoids constructing a general Place.
                                output_ << functionSignature(function, false) << " { ";
                                if (function.nativeBinding->exceptionBoundary != NativeExceptionBoundary::None)
                                    output_ << "try { ";
                                output_ << "return " << functionName(function.id) << "_borrow(";
                                for (std::size_t index = 0; index < function.parameters.size(); ++index)
                                {
                                    if (index)
                                        output_ << ", ";
                                    output_ << "_p" << index;
                                    if (module_.types.get(function.parameters[index].type).kind == TypeKind::Reference)
                                        output_ << ".read()";
                                }
                                output_ << ");";
                                emitNativeExceptionCatch(*function.nativeBinding);
                                output_ << " }\n\n";
                            }
                        }
                        continue;
                    }
                    if (receiverPlans_.contains(function.id.value()))
                    {
                        emitRawFunction(function, receiverEntryName(function), true);
                        currentReceiverPlan_ = nullptr;
                        // Keep the general Place entry for callbacks, exports and other ABI consumers.
                        // Its owner/lifetime token remains live throughout the private entry call.
                        output_ << functionSignature(function, false) << " { return " << receiverEntryName(function)
                                << "(wio::wir_backend::ObjectBorrow<" << objectName(function.ownerType)
                                << ">{_p0.Get()}); }\n\n";
                    }
                    else if (behavioralPipeline(function.id).empty())
                        emitRawFunction(function, functionName(function.id));
                    else
                        emitBehavioralFunction(function);
                }
                currentFunction_ = nullptr;
                currentBlock_ = nullptr;
            }

            const lowered::Function* entryFunction() const
            {
                if (module_.contract.application && module_.contract.application->entry)
                {
                    const auto found = functions_.find(module_.contract.application->entry.value());
                    if (found != functions_.end())
                        return found->second;
                }
                const auto found =
                    std::ranges::find_if(module_.functions, [](const lowered::Function& function)
                                         { return function.name == "Entry" || function.name == "main"; });
                return found == module_.functions.end() ? nullptr : &*found;
            }

            void emitMain()
            {
                if (!options_.emitMain || module_.contract.kind != ModuleKind::Program)
                    return;
                if (options_.emitLineDirectives)
                    output_ << "#line 1 \"<wio-generated>\"\n";
                if (module_.contract.application)
                {
                    output_ << "int main() { return _wio_app_host::run(); }\n";
                    return;
                }
                const lowered::Function* entry = entryFunction();
                if (!entry || entry->parameters.size() > 1)
                    return;
                const Type* resultType = module_.types.tryGet(entry->returnType);
                if (!resultType)
                    return;
                const bool hasArguments = entry->parameters.size() == 1;
                if (hasArguments)
                {
                    const Type* arguments = module_.types.tryGet(entry->parameters.front().type);
                    if (!arguments || arguments->kind != TypeKind::Array || arguments->arguments.size() != 1 ||
                        module_.types.get(arguments->arguments.front()).kind != TypeKind::String)
                        return;
                }
                output_ << (hasArguments ? "int main(int argc, char** argv) {\n" : "int main() {\n");
                if (hasArguments)
                    output_ << "    auto _wio_entry_arguments = wio::runtime::CollectEntryArguments(argc, argv);\n";
                const std::string invocation =
                    functionName(entry->id) + (hasArguments ? "(std::move(_wio_entry_arguments))" : "()");
                output_ << "    try {\n";
                if (resultType->kind == TypeKind::AsyncTask)
                {
                    output_ << "        wio::runtime::BindAsyncMainExecutor();\n        ";
                    if (module_.types.get(resultType->arguments.front()).kind == TypeKind::I32)
                        output_ << "return ";
                    output_ << "wio::wir_backend::RunEntry(" << invocation << ");\n";
                    if (module_.types.get(resultType->arguments.front()).kind != TypeKind::I32)
                        output_ << "        return 0;\n";
                }
                else if (resultType->kind == TypeKind::Void)
                    output_ << "        " << invocation << ";\n        return 0;\n";
                else if (resultType->kind == TypeKind::I32)
                    output_ << "        return " << invocation << ";\n";
                else
                    output_ << "        (void)" << invocation << ";\n        return 0;\n";
                output_ << "    } catch (const wio::runtime::RuntimeException& error) {\n"
                           "        std::cout << \"Runtime Error: \" << error.what() << '\\n';\n"
                           "        return 1;\n"
                           "    } catch (const std::exception& error) {\n"
                           "        std::cout << \"Runtime Error: Unhandled native exception: \" << error.what() "
                           "<< '\\n';\n"
                           "        return 1;\n"
                           "    } catch (...) {\n"
                           "        std::cout << \"Runtime Error: Unknown native exception\" << '\\n';\n"
                           "        return 1;\n"
                           "    }\n"
                           "}\n";
            }
        };
    } // namespace

    bool WirCppGenerationResult::succeeded() const
    {
        return std::ranges::none_of(diagnostics_, [](const WirCppDiagnostic& diagnostic)
                                    { return diagnostic.severity == WirCppDiagnosticSeverity::Error; });
    }

    WirCppGenerationResult WirCppBackend::generate(const wir::lowered::Module& module,
                                                   const WirCppBackendOptions& options) const
    {
        WirCppGenerationResult result;
        if (options.nativeBridgeOnly)
        {
            if (options.emitMain || !options.emitNativeTaskSidecars)
            {
                WirCppResultSink::addDiagnostic(
                    result,
                    {.code = "WCPP1220", .message = "native-only bridge requires no main and native task sidecars"});
                return result;
            }
            if (options.verifyInput)
            {
                const auto verification = wir::lowered::Verifier{}.verify(module);
                for (const auto& diagnostic : verification.diagnostics())
                    WirCppResultSink::addDiagnostic(
                        result, {.code = "WCPP1000",
                                 .message = "invalid Lowered WIR: " + diagnostic.code + ": " + diagnostic.message,
                                 .source = diagnostic.source,
                                 .function = diagnostic.function,
                                 .block = diagnostic.block});
                if (!verification.succeeded())
                    return result;
            }
            common::profiling::Scope scope("Backend.Cpp.NativeBridgePlan");
            const auto plan = WirNativeBridgePlan::build(module);
            scope.stop();
            auto bridgeOptions = options;
            // Verify the dependency closure even when the caller has already
            // verified the original full program. Missing edges are errors.
            bridgeOptions.verifyInput = true;
            Emitter{plan.module, result, bridgeOptions, plan.dynamicPayloadTypes}.run();
            return result;
        }
        Emitter{module, result, options}.run();
        return result;
    }
} // namespace wio::codegen
