#include "wio/wir/generic_specializer.h"
#include "wio/wir/native_abi_types.h"
#include "wio/sema/generic_support.h"
#include "wio/common/profiling.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <ranges>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace wio::wir
{
    namespace
    {
        using namespace typed;
        using Bindings = std::map<TypeId, TypeId>;

        struct IdHash
        {
            template <typename Tag> std::size_t operator()(const Id<Tag> id) const noexcept
            {
                return id.value();
            }
        };

        struct ExpandedPackValue
        {
            std::vector<ValueId> values;
            std::vector<TypeId> types;
        };

        bool parameterKind(TypeKind kind)
        {
            return kind == TypeKind::GenericParameter || kind == TypeKind::ConstGenericParameter ||
                   kind == TypeKind::GenericParameterPack;
        }

        class Materializer
        {
        public:
            Materializer(Module& module, std::size_t maximumBodies) : module_(module), maximumBodies_(maximumBodies)
            {
                templates_.reserve(module.functions.size());
                lifecycleTemplates_.reserve(module.functions.size() / 8 + 1);
                processedMethods_.reserve(module.types.size());
                instances_.reserve(module.functions.size() / 4 + 1);
                instanceKeys_.reserve(module.functions.size() / 4 + 1);
                instanceCounts_.reserve(module.functions.size() / 4 + 1);
                for (const Function& function : module.functions)
                {
                    templates_.emplace(function.id, function);
                    if (function.ownerType && function.parameters.size() == 1 && !function.isExternal &&
                        (function.name == "OnDestruct" || function.name == "OnConstruct" ||
                         function.name.ends_with("::OnDestruct") || function.name.ends_with("::OnConstruct")))
                        lifecycleTemplates_[module.types.get(function.ownerType).name].push_back(function.id);
                    nextId_ = std::max(nextId_, function.id.value() + 1);
                    if (function.genericOrigin && !function.specializationKey.empty())
                    {
                        instances_.emplace(function.specializationKey, function.id);
                        instanceKeys_.emplace(function.id, function.specializationKey);
                        ++instanceCounts_[function.genericOrigin];
                    }
                }
            }

            std::vector<SpecializationDiagnostic> run()
            {
                for (auto& entry : module_.contract.exports)
                {
                    if (entry.kind != ModuleExportKind::GenericFunctionSpecialization)
                        continue;
                    const auto source = templates_.find(entry.function);
                    if (source == templates_.end() || !openFunction(source->second) ||
                        (source->second.isExternal && !source->second.nativeBinding))
                        continue;
                    Instruction request;
                    request.callee = entry.function;
                    request.genericArguments = entry.genericArguments;
                    request.signatureTypes = entry.parameterTypes;
                    request.resultType = entry.returnType;
                    entry.function = instantiate(request);
                    const auto concrete = std::ranges::find(module_.functions, entry.function, &Function::id);
                    if (concrete != module_.functions.end())
                    {
                        entry.parameterTypes.clear();
                        entry.parameterTypes.reserve(concrete->parameters.size());
                        for (const Parameter& parameter : concrete->parameters)
                            entry.parameterTypes.push_back(parameter.type);
                        entry.returnType = concrete->returnType;
                    }
                }
                // Appending a body grows this worklist. Cache entries are registered
                // before visiting it, so self/mutual recursion closes on existing IDs.
                common::profiling::Scope worklistScope("WIR.Specialize.Worklist");
                materializeMethods();
                std::size_t index = 0;
                while (diagnostics_.empty())
                {
                    for (; index < module_.functions.size() && diagnostics_.empty(); ++index)
                    {
                        if (openFunction(module_.functions[index]))
                            continue;
                        Function function = module_.functions[index];
                        for (auto& block : function.blocks)
                            for (auto& instruction : block.instructions)
                            {
                                if (!instruction.callee)
                                    continue;
                                const auto source = templates_.find(instruction.callee);
                                if (source == templates_.end() ||
                                    (source->second.isExternal && !source->second.nativeBinding) ||
                                    !openFunction(source->second))
                                    continue;
                                instruction.callee = instantiate(instruction);
                                if (const auto key = instanceKeys_.find(instruction.callee); key != instanceKeys_.end())
                                    instruction.specializationKey = key->second;
                                const auto concrete =
                                    std::ranges::find(module_.functions, instruction.callee, &Function::id);
                                if (concrete == module_.functions.end() ||
                                    concrete->parameters.size() != instruction.operands.size() ||
                                    instruction.signatureTypes.size() != instruction.operands.size())
                                    continue;
                                for (std::size_t argumentIndex = 0; argumentIndex < instruction.operands.size();
                                     ++argumentIndex)
                                {
                                    const TypeId oldType = instruction.signatureTypes[argumentIndex];
                                    // A closure body's hidden parameters are references to its capture storage,
                                    // while ClosureCreate consumes the captured values themselves. Reconcile
                                    // those operands against the concrete capture layout, not the hidden ABI.
                                    const TypeId concreteType = instruction.opcode == Opcode::ClosureCreate &&
                                                                        argumentIndex < concrete->captures.size()
                                                                    ? concrete->captures[argumentIndex].type
                                                                    : concrete->parameters[argumentIndex].type;
                                    if (oldType == concreteType)
                                        continue;
                                    instruction.signatureTypes[argumentIndex] = concreteType;
                                    for (auto& definingBlock : function.blocks)
                                    {
                                        const auto definition = std::ranges::find(definingBlock.instructions,
                                                                                  instruction.operands[argumentIndex],
                                                                                  &Instruction::result);
                                        if (definition == definingBlock.instructions.end() ||
                                            definition->resultType != oldType)
                                            continue;
                                        definition->resultType = concreteType;
                                        if (definition->targetType == oldType)
                                            definition->targetType = concreteType;
                                        break;
                                    }
                                }
                            }
                        module_.functions[index] = std::move(function);
                    }

                    const std::size_t functionCount = module_.functions.size();
                    materializeMethods();
                    if (module_.functions.size() == functionCount)
                        break;
                }
                worklistScope.stop();
                if (diagnostics_.empty())
                {
                    common::profiling::Scope ownershipScope("WIR.Specialize.FinalizeOwnership");
                    for (Function& function : module_.functions)
                        materializeOwnedLoads(function);
                }
                if (diagnostics_.empty())
                {
                    common::profiling::Scope reflectionScope("WIR.Specialize.RefreshReflection");
                    refreshReflectionLayouts();
                }
                return std::move(diagnostics_);
            }

        private:
            using OpenNominalIndex = std::unordered_map<std::string, std::vector<TypeId>>;

            OpenNominalIndex indexOpenNominals() const
            {
                OpenNominalIndex result;
                result.reserve(module_.types.size() / 4);
                for (std::size_t i = 0; i < module_.types.size(); ++i)
                {
                    const TypeId id{static_cast<TypeId::ValueType>(i)};
                    const Type& type = module_.types.get(id);
                    if (type.kind == TypeKind::Named && openType(id))
                        result[type.name].push_back(id);
                }
                return result;
            }

            void materializeTypeMethods(TypeId id, const OpenNominalIndex& openNominalsByName)
            {
                if (openType(id) || openMethodLayouts(id))
                {
                    const Type candidate = module_.types.get(id);
                    const bool concreteNominalArguments =
                        candidate.kind == TypeKind::Named && !candidate.arguments.empty() &&
                        std::ranges::none_of(candidate.arguments,
                                             [&](const TypeId argument) { return openType(argument); });
                    if (concreteNominalArguments)
                    {
                        const auto primaries = openNominalsByName.find(candidate.name);
                        if (primaries != openNominalsByName.end())
                        {
                            for (const TypeId primaryId : primaries->second)
                            {
                                if (primaryId == id)
                                    continue;
                                Bindings bindings;
                                if (!bind(primaryId, id, bindings))
                                    continue;
                                Bindings cache;
                                (void)substitute(primaryId, bindings, cache);
                                break;
                            }
                        }
                    }
                }
                if (openType(id))
                    return;

                const Type& currentType = module_.types.get(id);
                if (const auto found = processedMethods_.find(id);
                    found != processedMethods_.end() && found->second == currentType.methods)
                    return;
                const bool hasLifecycle =
                    currentType.nominalKind == NominalKind::Object && lifecycleTemplates_.contains(currentType.name);
                if (currentType.methods.empty() && !hasLifecycle)
                    return;

                auto methods = currentType.methods;
                std::unordered_set<std::uint32_t> unavailableSlots;
                for (auto& method : methods)
                {
                    const auto source = templates_.find(method.function);
                    if (method.isAbstract || source == templates_.end() ||
                        (source->second.isExternal && !source->second.nativeBinding) || !openFunction(source->second) ||
                        !source->second.genericParameters.empty())
                        continue;
                    TypeId owner = id;
                    const std::string ownerName = module_.types.get(source->second.ownerType).name;
                    std::unordered_set<TypeId, IdHash> visited;
                    std::function<TypeId(TypeId)> findOwner = [&](TypeId candidate) -> TypeId
                    {
                        if (!visited.insert(candidate).second)
                            return {};
                        const Type& type = module_.types.get(candidate);
                        if (type.name == ownerName)
                            return candidate;
                        for (TypeId base : type.baseTypes)
                            if (TypeId found = findOwner(base))
                                return found;
                        return {};
                    };
                    owner = findOwner(id);
                    if (!owner)
                        continue;

                    Bindings ownerBindings;
                    if (!bind(source->second.ownerType, owner, ownerBindings))
                        continue;
                    const bool unavailable =
                        hasUnavailablePackElement(source->second.returnType, ownerBindings) ||
                        std::ranges::any_of(source->second.parameters | std::views::drop(1),
                                            [&](const Parameter& parameter)
                                            { return hasUnavailablePackElement(parameter.type, ownerBindings); });
                    if (unavailable)
                    {
                        // A bound pack has no such member signature. Keep the
                        // original slots of applicable members stable; do not
                        // turn an open implementation into a dispatch target.
                        unavailableSlots.insert(method.slot);
                        continue;
                    }
                    Bindings cache;
                    // A concrete semantic type can be interned before its
                    // generic declaration has finished populating every
                    // layout snapshot. The source function is the stable
                    // callable contract; derive the concrete method
                    // signature from it instead of re-specializing a
                    // possibly stale method-layout copy.
                    method.returnType = substitute(source->second.returnType, ownerBindings, cache);
                    std::vector<TypeId> concreteParameters;
                    for (std::size_t parameterIndex = 1; parameterIndex < source->second.parameters.size();
                         ++parameterIndex)
                    {
                        const TypeId parameter = source->second.parameters[parameterIndex].type;
                        const TypeId concrete = substitute(parameter, ownerBindings, cache);
                        const Type& concreteType = module_.types.get(concrete);
                        if ((concreteType.kind == TypeKind::TypePack || concreteType.kind == TypeKind::ValuePack) &&
                            !openType(concrete))
                            concreteParameters.insert(concreteParameters.end(), concreteType.arguments.begin(),
                                                      concreteType.arguments.end());
                        else
                            concreteParameters.push_back(concrete);
                    }
                    method.parameterTypes = std::move(concreteParameters);
                    if (openType(method.returnType) ||
                        std::ranges::any_of(method.parameterTypes,
                                            [&](const TypeId parameter) { return openType(parameter); }))
                        continue;

                    Type receiver = module_.types.get(source->second.parameters.front().type);
                    receiver.arguments = {owner};
                    Instruction request;
                    request.callee = method.function;
                    request.signatureTypes = {module_.types.intern(std::move(receiver))};
                    request.signatureTypes.insert(request.signatureTypes.end(), method.parameterTypes.begin(),
                                                  method.parameterTypes.end());
                    request.resultType = method.returnType;
                    method.function = instantiate(request);
                }
                if (!unavailableSlots.empty())
                {
                    std::erase_if(methods,
                                  [&](const MethodLayout& method) { return unavailableSlots.contains(method.slot); });
                    auto& removed = unavailableMethodSlots_[id];
                    removed.insert(unavailableSlots.begin(), unavailableSlots.end());
                }
                if (module_.types.get(id).methods != methods)
                {
                    module_.types.getMutable(id).methods = methods;
                    noteTypeMutation();
                }
                processedMethods_[id] = std::move(methods);

                const Type concrete = module_.types.get(id);
                if (concrete.nominalKind != NominalKind::Object)
                    return;
                const auto lifecycle = lifecycleTemplates_.find(concrete.name);
                if (lifecycle == lifecycleTemplates_.end())
                    return;
                for (const auto functionId : lifecycle->second)
                {
                    const auto& source = templates_.at(functionId);
                    if (!source.ownerType || source.parameters.size() != 1 || source.isExternal ||
                        !openFunction(source) || module_.types.get(source.ownerType).name != concrete.name ||
                        (source.name != "OnDestruct" && source.name != "OnConstruct" &&
                         !source.name.ends_with("::OnDestruct") && !source.name.ends_with("::OnConstruct")))
                        continue;
                    Type receiver = module_.types.get(source.parameters.front().type);
                    receiver.arguments = {id};
                    Instruction request;
                    request.callee = functionId;
                    request.signatureTypes = {module_.types.intern(std::move(receiver))};
                    request.resultType = module_.types.voidType();
                    (void)instantiate(request);
                }
            }

            void materializeMethods()
            {
                if (materializedTypeCount_ == module_.types.size() &&
                    materializedTypeGeneration_ == typeMutationGeneration_)
                    return;

                common::profiling::Scope scope("WIR.Specialize.MaterializeMethods");
                std::size_t observedTypeCount = 0;
                std::uint64_t observedGeneration = 0;
                do
                {
                    observedTypeCount = module_.types.size();
                    observedGeneration = typeMutationGeneration_;
                    const OpenNominalIndex openNominalsByName = indexOpenNominals();
                    for (std::size_t i = 0; i < module_.types.size() && diagnostics_.empty(); ++i)
                    {
                        materializeTypeMethods(TypeId{static_cast<TypeId::ValueType>(i)}, openNominalsByName);
                    }
                } while (diagnostics_.empty() &&
                         (observedTypeCount != module_.types.size() || observedGeneration != typeMutationGeneration_));

                materializedTypeCount_ = module_.types.size();
                materializedTypeGeneration_ = typeMutationGeneration_;
            }

            Module& module_;
            std::unordered_map<FunctionId, Function, IdHash> templates_;
            std::unordered_map<std::string, std::vector<FunctionId>> lifecycleTemplates_;
            std::unordered_map<TypeId, std::vector<MethodLayout>, IdHash> processedMethods_;
            std::unordered_map<TypeId, std::unordered_set<std::uint32_t>, IdHash> unavailableMethodSlots_;
            std::unordered_map<std::string, FunctionId> instances_;
            std::unordered_map<FunctionId, std::string, IdHash> instanceKeys_;
            std::unordered_map<FunctionId, std::size_t, IdHash> instanceCounts_;
            std::vector<SpecializationDiagnostic> diagnostics_;
            std::string lastBindMismatch_;
            FunctionId::ValueType nextId_ = 0;
            std::size_t maximumBodies_;
            std::size_t materializedTypeCount_ = (std::numeric_limits<std::size_t>::max)();
            std::uint64_t typeMutationGeneration_ = 0;
            std::uint64_t materializedTypeGeneration_ = (std::numeric_limits<std::uint64_t>::max)();
            mutable std::vector<std::uint8_t> openTypeCache_;
            mutable std::size_t openTypeCacheTypeCount_ = 0;
            mutable std::uint64_t openTypeCacheGeneration_ = (std::numeric_limits<std::uint64_t>::max)();

            void noteTypeMutation()
            {
                ++typeMutationGeneration_;
            }

            void refreshReflectionLayouts()
            {
                std::unordered_map<FunctionId, const Function*, IdHash> implementations;
                implementations.reserve(module_.functions.size());
                for (const auto& function : module_.functions)
                    implementations.emplace(function.id, &function);
                std::unordered_map<FunctionId, std::vector<std::uint64_t>, IdHash> declarationAttributes;
                for (const auto& descriptor : module_.contract.reflection)
                    for (const auto& method : descriptor.methods)
                        declarationAttributes.try_emplace(method.function, method.attributes);
                for (ReflectionDescriptor& descriptor : module_.contract.reflection)
                {
                    const Type* type = module_.types.tryGet(descriptor.type);
                    if (!type || type->kind != TypeKind::Named)
                        continue;

                    if (descriptor.fields.empty())
                    {
                        descriptor.fields.reserve(type->fields.size());
                        for (const FieldLayout& field : type->fields)
                            descriptor.fields.push_back(ReflectedFieldDescriptor{
                                .stableId =
                                    stableModuleHash(std::to_string(descriptor.stableTypeId) + ":field:" + field.name),
                                .name = field.name,
                                .type = field.type,
                                .visibility = field.visibility,
                                .isMutable = field.isMutable});
                    }
                    if (openType(descriptor.type))
                        continue;
                    if (const auto removed = unavailableMethodSlots_.find(descriptor.type);
                        removed != unavailableMethodSlots_.end())
                        std::erase_if(descriptor.methods, [&](const ReflectedMethodDescriptor& method)
                                      { return removed->second.contains(method.slot); });
                    for (const auto& method : type->methods)
                    {
                        const auto found = implementations.find(method.function);
                        if (found == implementations.end())
                            continue;
                        const auto* implementation = found->second;
                        auto reflected = std::ranges::find_if(
                            descriptor.methods, [&](const auto& existing)
                            { return existing.name == method.name && existing.slot == method.slot; });
                        if (reflected != descriptor.methods.end() && reflected->function == method.function)
                            continue;
                        std::string key = std::to_string(descriptor.stableTypeId) + ":method:" + method.name + "(";
                        std::vector<TypeId> parameters;
                        for (const auto& parameter : implementation->parameters | std::views::drop(1))
                        {
                            parameters.push_back(parameter.type);
                            key += nativeAbiTypeKey(module_.types, parameter.type) + ";";
                        }
                        key += ")->" + nativeAbiTypeKey(module_.types, implementation->returnType);
                        ReflectedMethodDescriptor updated{.stableId = stableModuleHash(key),
                                                          .name = method.name,
                                                          .function = method.function,
                                                          .returnType = implementation->returnType,
                                                          .parameterTypes = std::move(parameters),
                                                          .slot = method.slot,
                                                          .isAsync = implementation->isAsync,
                                                          .visibility = method.visibility};
                        const auto origin =
                            implementation->genericOrigin ? implementation->genericOrigin : method.function;
                        if (const auto attributes = declarationAttributes.find(origin);
                            attributes != declarationAttributes.end())
                            updated.attributes = attributes->second;
                        if (reflected == descriptor.methods.end())
                            descriptor.methods.push_back(std::move(updated));
                        else
                            *reflected = std::move(updated);
                    }
                }
            }

            struct OpenTypeResult
            {
                bool open = false;
                bool encounteredCycle = false;
            };

            OpenTypeResult openTypeCached(TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type)
                    return {};
                std::uint8_t& state = openTypeCache_[id.value()];
                if (state == 3)
                    return {.open = true};
                if (state == 2)
                    return {};
                if (state == 1)
                    return {.encounteredCycle = true};
                state = 1;
                if (parameterKind(type->kind))
                {
                    state = 3;
                    return {.open = true};
                }
                if ((type->kind == TypeKind::ValuePack || type->kind == TypeKind::TypePack ||
                     type->kind == TypeKind::PackStorage) &&
                    type->arguments.empty())
                {
                    const bool open = !type->name.empty();
                    state = open ? 3 : 2;
                    return {.open = open};
                }

                bool encounteredCycle = false;
                const auto observe = [&](const TypeId nested)
                {
                    const OpenTypeResult result = openTypeCached(nested);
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
            bool openType(TypeId id) const
            {
                if (openTypeCacheTypeCount_ != module_.types.size() ||
                    openTypeCacheGeneration_ != typeMutationGeneration_)
                {
                    openTypeCache_.assign(module_.types.size(), 0);
                    openTypeCacheTypeCount_ = module_.types.size();
                    openTypeCacheGeneration_ = typeMutationGeneration_;
                }
                return openTypeCached(id).open;
            }
            bool openMethodLayouts(TypeId id) const
            {
                const Type* type = module_.types.tryGet(id);
                return type &&
                       std::ranges::any_of(type->methods,
                                           [&](const MethodLayout& method)
                                           {
                                               return openType(method.returnType) ||
                                                      std::ranges::any_of(method.parameterTypes, [&](TypeId parameter)
                                                                          { return openType(parameter); });
                                           });
            }
            bool hasUnavailablePackElement(TypeId id, const Bindings& bindings) const
            {
                std::unordered_set<TypeId, IdHash> visited;
                std::function<bool(TypeId)> visit = [&](TypeId current)
                {
                    const Type* type = module_.types.tryGet(current);
                    if (!type || !visited.insert(current).second)
                        return false;
                    if (type->kind == TypeKind::GenericParameter)
                        if (const auto element = sema::generic_support::tryParsePackElementBindingName(type->name))
                            for (const auto& [parameter, bound] : bindings)
                            {
                                const Type& parameterType = module_.types.get(parameter);
                                const Type& pack = module_.types.get(bound);
                                if (parameterType.kind == TypeKind::GenericParameterPack &&
                                    parameterType.name == element->packName && !openType(bound) &&
                                    (pack.kind == TypeKind::TypePack || pack.kind == TypeKind::ValuePack ||
                                     pack.kind == TypeKind::PackStorage) &&
                                    !sema::generic_support::tryResolveConcretePackElementIndex(*element,
                                                                                               pack.arguments.size()))
                                    return true;
                            }
                    return visit(type->extentParameter) || std::ranges::any_of(type->arguments, visit);
                };
                return visit(id);
            }
            bool typeReferencesBindings(TypeId id, const Bindings& bindings,
                                        std::unordered_set<TypeId, IdHash>& visiting) const
            {
                if (!id)
                    return false;
                if (bindings.contains(id))
                    return true;
                const Type* type = module_.types.tryGet(id);
                if (!type || !visiting.insert(id).second)
                    return false;
                const bool references =
                    typeReferencesBindings(type->extentParameter, bindings, visiting) ||
                    std::ranges::any_of(type->arguments, [&](const TypeId argument)
                                        { return typeReferencesBindings(argument, bindings, visiting); });
                visiting.erase(id);
                return references;
            }
            bool methodLayoutsReferenceBindings(TypeId id, const Bindings& bindings) const
            {
                const Type* type = module_.types.tryGet(id);
                if (!type)
                    return false;
                return std::ranges::any_of(type->methods,
                                           [&](const MethodLayout& method)
                                           {
                                               std::unordered_set<TypeId, IdHash> visiting;
                                               if (typeReferencesBindings(method.returnType, bindings, visiting))
                                                   return true;
                                               return std::ranges::any_of(
                                                   method.parameterTypes,
                                                   [&](const TypeId parameter)
                                                   {
                                                       std::unordered_set<TypeId, IdHash> parameterVisiting;
                                                       return typeReferencesBindings(parameter, bindings,
                                                                                     parameterVisiting);
                                                   });
                                           });
            }
            bool openFunction(const Function& function) const
            {
                return !function.genericParameters.empty() || openType(function.returnType) ||
                       openType(function.ownerType) ||
                       std::ranges::any_of(function.parameters, [&](const Parameter& p) { return openType(p.type); });
            }
            void fail(std::string message, SourceSpan source)
            {
                diagnostics_.push_back({"WIR3100", std::move(message), source});
            }
            bool bind(TypeId pattern, TypeId actual, Bindings& bindings)
            {
                if (!module_.types.tryGet(pattern) || !module_.types.tryGet(actual))
                    return pattern == actual;
                // Recursive binding may intern normalized constants; do not keep
                // pointers into the growable type table across recursive calls.
                const Type patternType = module_.types.get(pattern), actualType = module_.types.get(actual);
                const Type* p = &patternType;
                const Type* a = &actualType;
                if (nativeAbiTypeKey(module_.types, pattern) == nativeAbiTypeKey(module_.types, actual))
                    return true;
                if (parameterKind(p->kind))
                {
                    const auto [it, inserted] = bindings.emplace(pattern, actual);
                    if (inserted || it->second == actual)
                        return true;
                    const Type& previous = module_.types.get(it->second);
                    if (nativeAbiTypeKey(module_.types, it->second) == nativeAbiTypeKey(module_.types, actual))
                        return true;
                    const bool previousPack = previous.kind == TypeKind::TypePack ||
                                              previous.kind == TypeKind::ValuePack ||
                                              previous.kind == TypeKind::PackStorage;
                    const bool actualPack = a->kind == TypeKind::TypePack || a->kind == TypeKind::ValuePack ||
                                            a->kind == TypeKind::PackStorage;
                    if (previousPack && actualPack && previous.arguments == a->arguments)
                        return true;
                    lastBindMismatch_ = "parameter #" + std::to_string(pattern.value()) + " was bound to #" +
                                        std::to_string(it->second.value()) + " (" +
                                        nativeAbiTypeKey(module_.types, it->second) + ") but inferred #" +
                                        std::to_string(actual.value()) + " (" +
                                        nativeAbiTypeKey(module_.types, actual) + ")";
                    return false;
                }
                if (p->kind == TypeKind::Named && a->kind == TypeKind::Named && p->name != a->name)
                {
                    for (const TypeId base : a->baseTypes)
                    {
                        Bindings candidate = bindings;
                        if (bind(pattern, base, candidate))
                        {
                            bindings = std::move(candidate);
                            return true;
                        }
                    }
                    return false;
                }
                const bool hasTrailingPack = !p->arguments.empty() && module_.types.get(p->arguments.back()).kind ==
                                                                          TypeKind::GenericParameterPack;
                if (p->kind == a->kind && hasTrailingPack)
                {
                    if (p->kind == TypeKind::Named && p->name != a->name)
                        return false;
                    const std::size_t fixedCount = p->arguments.size() - 1;
                    if (a->arguments.size() < fixedCount)
                        return false;
                    for (std::size_t i = 0; i < fixedCount; ++i)
                        if (!bind(p->arguments[i], a->arguments[i], bindings))
                            return false;
                    Type pack{.kind = TypeKind::TypePack, .name = module_.types.get(p->arguments.back()).name};
                    pack.arguments.insert(pack.arguments.end(), a->arguments.begin() + fixedCount, a->arguments.end());
                    if (!openType(actual))
                        pack.name.clear();
                    return bind(p->arguments.back(), module_.types.intern(std::move(pack)), bindings);
                }
                if (p->kind != a->kind || p->arguments.size() != a->arguments.size())
                    return false;
                if (p->extentParameter)
                {
                    if (!a->staticExtent)
                        return false;
                    Type constant{.kind = TypeKind::ConstValue,
                                  .name = std::to_string(*a->staticExtent),
                                  .arguments = module_.types.get(p->extentParameter).arguments};
                    if (!bind(p->extentParameter, module_.types.intern(std::move(constant)), bindings))
                        return false;
                }
                else if (p->staticExtent != a->staticExtent)
                    return false;
                if (p->kind == TypeKind::Named && p->name != a->name)
                    return false;
                if (p->arguments.empty())
                    return pattern == actual;
                for (std::size_t i = 0; i < p->arguments.size(); ++i)
                    if (!bind(p->arguments[i], a->arguments[i], bindings))
                        return false;
                return true;
            }

            TypeId substitute(TypeId id, const Bindings& bindings, Bindings& cache)
            {
                if (!id)
                    return id;
                if (const auto it = bindings.find(id); it != bindings.end())
                    return it->second;
                if (const auto it = cache.find(id); it != cache.end())
                    return it->second;
                Type type = module_.types.get(id);
                if (type.kind == TypeKind::GenericParameter)
                {
                    if (const auto element = sema::generic_support::tryParsePackElementBindingName(type.name))
                    {
                        for (const auto& [parameter, bound] : bindings)
                        {
                            const Type& parameterType = module_.types.get(parameter);
                            const Type& pack = module_.types.get(bound);
                            if (parameterType.kind != TypeKind::GenericParameterPack ||
                                parameterType.name != element->packName)
                                continue;
                            if (const auto index = sema::generic_support::tryResolveConcretePackElementIndex(
                                    *element, pack.arguments.size()))
                                return pack.arguments[*index];
                        }
                    }
                }
                if (!openType(id))
                    return id;
                if ((type.kind == TypeKind::ValuePack || type.kind == TypeKind::TypePack ||
                     type.kind == TypeKind::PackStorage) &&
                    type.arguments.empty() && !type.name.empty())
                {
                    for (const auto& [parameter, bound] : bindings)
                    {
                        const Type& parameterType = module_.types.get(parameter);
                        const Type& pack = module_.types.get(bound);
                        if (parameterType.kind == TypeKind::GenericParameterPack && parameterType.name == type.name)
                        {
                            type.arguments = pack.arguments;
                            if (!openType(bound))
                                type.name.clear();
                            break;
                        }
                    }
                }
                std::vector<TypeId> arguments;
                for (const TypeId argument : type.arguments)
                {
                    if (type.kind == TypeKind::Named || type.kind == TypeKind::TypePack ||
                        type.kind == TypeKind::ValuePack)
                    {
                        if (const Type* pack = boundPack(argument, bindings))
                        {
                            arguments.insert(arguments.end(), pack->arguments.begin(), pack->arguments.end());
                            continue;
                        }
                    }
                    arguments.push_back(substitute(argument, bindings, cache));
                }
                type.arguments = std::move(arguments);
                if ((type.kind == TypeKind::ValuePack || type.kind == TypeKind::TypePack ||
                     type.kind == TypeKind::PackStorage) &&
                    !type.arguments.empty() &&
                    std::ranges::none_of(type.arguments, [&](const TypeId argument) { return openType(argument); }))
                {
                    type.name.clear();
                }
                if (type.extentParameter)
                {
                    const TypeId extent = substitute(type.extentParameter, bindings, cache);
                    const Type constant = module_.types.get(extent);
                    std::size_t value = 0;
                    const auto parsed =
                        std::from_chars(constant.name.data(), constant.name.data() + constant.name.size(), value);
                    if (constant.kind == TypeKind::ConstValue && parsed.ec == std::errc{} &&
                        parsed.ptr == constant.name.data() + constant.name.size())
                    {
                        type.staticExtent = value;
                        type.extentParameter = {};
                    }
                }
                TypeId result;
                if (type.kind == TypeKind::Named)
                {
                    const std::size_t oldTypeCount = module_.types.size();
                    result = module_.types.internNominal(type);
                    if (module_.types.size() != oldTypeCount)
                        noteTypeMutation();
                    cache[id] = result;
                    // Sema may already have selected a different field layout
                    // for these concrete arguments (e.g. Buffer<T, 4>). The
                    // primary signature supplies identity, not that layout.
                    const Type& selected = module_.types.get(result);
                    if (selected.hasSpecializedLayout && !openType(result))
                        type = selected;
                }
                for (TypeId& base : type.baseTypes)
                    base = substitute(base, bindings, cache);
                for (FieldLayout& field : type.fields)
                    field.type = substitute(field.type, bindings, cache);
                for (MethodLayout& method : type.methods)
                {
                    method.returnType = substitute(method.returnType, bindings, cache);
                    std::vector<TypeId> concreteParameters;
                    for (const TypeId parameter : method.parameterTypes)
                    {
                        const TypeId concrete = substitute(parameter, bindings, cache);
                        const Type& concreteType = module_.types.get(concrete);
                        if ((concreteType.kind == TypeKind::TypePack || concreteType.kind == TypeKind::ValuePack) &&
                            !openType(concrete))
                            concreteParameters.insert(concreteParameters.end(), concreteType.arguments.begin(),
                                                      concreteType.arguments.end());
                        else
                            concreteParameters.push_back(concrete);
                    }
                    method.parameterTypes = std::move(concreteParameters);
                }
                if (type.kind == TypeKind::Named && type.nominalKind == NominalKind::Component &&
                    std::ranges::none_of(type.arguments, [&](const TypeId argument) { return openType(argument); }))
                {
                    const bool managedField =
                        std::ranges::any_of(type.fields,
                                            [&](const FieldLayout& field)
                                            {
                                                const Type* fieldType = module_.types.tryGet(field.type);
                                                return fieldType && fieldType->cleanup != CleanupKind::None;
                                            });
                    // Open generic components conservatively require cleanup because their
                    // arguments may own resources. Once all arguments are concrete, derive
                    // the contract from the substituted layout. Carrying the open cleanup
                    // bit into Pair<i32, i32> would make already-built stores require
                    // Replace and invent drops that the source value never needed.
                    type.cleanup = type.hasDestructor || managedField ? CleanupKind::DestroyValue : CleanupKind::None;
                }
                if (result)
                {
                    // Refresh ordinary signature snapshots with the substituted
                    // declaration layout. Semantically selected specializations
                    // were preserved above and remain authoritative instead.
                    const Type& existing = module_.types.get(result);
                    const bool hasMaterializedMethods =
                        std::ranges::any_of(existing.methods, [&](const MethodLayout& method)
                                            { return !templates_.contains(method.function); });
                    if (hasMaterializedMethods)
                        type.methods = existing.methods;
                    if (existing != type)
                    {
                        module_.types.getMutable(result) = std::move(type);
                        noteTypeMutation();
                    }
                }
                else
                {
                    const std::size_t oldTypeCount = module_.types.size();
                    result = module_.types.intern(std::move(type));
                    if (module_.types.size() != oldTypeCount)
                        noteTypeMutation();
                }
                cache[id] = result;
                return result;
            }

            ValueOwnership ownership(TypeId id, ValueOwnership old) const
            {
                const Type& type = module_.types.get(id);
                if (type.ownership == OwnershipModel::Trivial)
                    return ValueOwnership::Trivial;
                if (type.ownership == OwnershipModel::Borrowed)
                    return ValueOwnership::Borrowed;
                return old == ValueOwnership::Borrowed ? old : ValueOwnership::Owned;
            }

            const Type* boundPack(const TypeId id, const Bindings& bindings) const
            {
                const auto found = bindings.find(id);
                if (found == bindings.end())
                    return nullptr;
                const Type* pack = module_.types.tryGet(found->second);
                return pack && (pack->kind == TypeKind::TypePack || pack->kind == TypeKind::ValuePack ||
                                pack->kind == TypeKind::PackStorage)
                           ? pack
                           : nullptr;
            }

            bool expandPackParameters(Function& function, const Bindings& bindings)
            {
                ValueId::ValueType nextValue = 0;
                std::size_t instructionCount = 0;
                const auto observe = [&](const ValueId value)
                {
                    if (value)
                        nextValue = std::max(nextValue, static_cast<ValueId::ValueType>(value.value() + 1));
                };
                for (const Parameter& parameter : function.parameters)
                    observe(parameter.id);
                for (const BasicBlock& block : function.blocks)
                {
                    instructionCount += block.instructions.size();
                    for (const Parameter& parameter : block.parameters)
                        observe(parameter.id);
                    for (const Instruction& instruction : block.instructions)
                        observe(instruction.result);
                }

                std::unordered_map<ValueId, ExpandedPackValue, IdHash> expansions;
                expansions.reserve(function.parameters.size() + instructionCount / 8 + 1);
                std::vector<Parameter> parameters;
                parameters.reserve(function.parameters.size());
                for (const Parameter& parameter : function.parameters)
                {
                    const Type* parameterType = module_.types.tryGet(parameter.type);
                    const Type* pack = parameterType && parameterType->kind == TypeKind::GenericParameterPack
                                           ? boundPack(parameter.type, bindings)
                                           : nullptr;
                    if (!pack)
                    {
                        parameters.push_back(parameter);
                        continue;
                    }

                    ExpandedPackValue expansion;
                    expansion.types = pack->arguments;
                    for (std::size_t index = 0; index < pack->arguments.size(); ++index)
                    {
                        const TypeId type = pack->arguments[index];
                        const ValueId value{nextValue++};
                        expansion.values.push_back(value);
                        parameters.push_back(Parameter{.id = value,
                                                       .name = parameter.name + "[" + std::to_string(index) + "]",
                                                       .type = type,
                                                       .ownership = ownership(type, parameter.ownership),
                                                       .borrowLifetime = parameter.borrowLifetime,
                                                       .source = parameter.source});
                    }
                    expansions.emplace(parameter.id, std::move(expansion));
                }
                function.parameters = std::move(parameters);

                const auto referencesPack = [&](const Instruction& instruction)
                {
                    return std::ranges::any_of(instruction.operands,
                                               [&](const ValueId operand) { return expansions.contains(operand); });
                };
                for (BasicBlock& block : function.blocks)
                {
                    std::vector<Instruction> instructions;
                    instructions.reserve(block.instructions.size());
                    std::unordered_map<ValueId, TypeId, IdHash> specializedValues;
                    std::unordered_map<ValueId, TypeId, IdHash> specializedPlaces;
                    specializedValues.reserve(block.instructions.size());
                    specializedPlaces.reserve(block.instructions.size() / 4 + 1);
                    for (Instruction instruction : block.instructions)
                    {
                        if (instruction.opcode == Opcode::PlaceInit && instruction.operands.size() == 2)
                        {
                            const auto sourceType = specializedValues.find(instruction.operands[1]);
                            if (sourceType != specializedValues.end())
                            {
                                specializedPlaces[instruction.operands[0]] = sourceType->second;
                                const auto place =
                                    std::ranges::find(instructions, instruction.operands[0], &Instruction::result);
                                if (place != instructions.end())
                                {
                                    Type reference = module_.types.get(place->resultType);
                                    if (reference.kind == TypeKind::Reference && reference.arguments.size() == 1)
                                    {
                                        reference.arguments.front() = sourceType->second;
                                        place->resultType = module_.types.intern(std::move(reference));
                                    }
                                }
                            }
                        }
                        if (instruction.opcode == Opcode::Load && instruction.operands.size() == 1)
                        {
                            const auto placeType = specializedPlaces.find(instruction.operands.front());
                            if (placeType != specializedPlaces.end())
                            {
                                instruction.resultType = placeType->second;
                                specializedValues[instruction.result] = placeType->second;
                            }
                        }
                        if (instruction.opcode == Opcode::IteratorCreate && instruction.operands.size() == 1)
                        {
                            const auto sourceType = specializedValues.find(instruction.operands.front());
                            if (sourceType != specializedValues.end())
                            {
                                Type iterator = module_.types.get(instruction.resultType);
                                if (iterator.kind == TypeKind::Iterator && iterator.arguments.size() == 1)
                                {
                                    iterator.arguments.front() = sourceType->second;
                                    instruction.resultType = module_.types.intern(std::move(iterator));
                                    specializedValues[instruction.result] = instruction.resultType;
                                }
                            }
                        }
                        for (std::size_t index = 0;
                             index < instruction.operands.size() && index < instruction.signatureTypes.size(); ++index)
                        {
                            if (const auto type = specializedValues.find(instruction.operands[index]);
                                type != specializedValues.end())
                            {
                                instruction.signatureTypes[index] = type->second;
                            }
                        }
                        if (instruction.opcode == Opcode::LocalPlace)
                        {
                            const Type* reference = module_.types.tryGet(instruction.resultType);
                            const Type* pack =
                                reference && reference->kind == TypeKind::Reference && reference->arguments.size() == 1
                                    ? boundPack(reference->arguments.front(), bindings)
                                    : nullptr;
                            if (pack)
                            {
                                expansions[instruction.result] = ExpandedPackValue{.types = pack->arguments};
                                continue;
                            }
                        }
                        if (instruction.opcode == Opcode::PlaceInit && instruction.operands.size() == 2 &&
                            expansions.contains(instruction.operands[0]) &&
                            expansions.contains(instruction.operands[1]))
                        {
                            expansions[instruction.operands[0]] = expansions.at(instruction.operands[1]);
                            continue;
                        }
                        if (instruction.opcode == Opcode::Load && instruction.operands.size() == 1 &&
                            expansions.contains(instruction.operands.front()))
                        {
                            expansions[instruction.result] = expansions.at(instruction.operands.front());
                            continue;
                        }
                        if (instruction.opcode == Opcode::IntrinsicCall &&
                            instruction.intrinsicFamily == IntrinsicFamily::Pack)
                        {
                            const ExpandedPackValue* expansion =
                                instruction.operands.size() == 1 && expansions.contains(instruction.operands.front())
                                    ? &expansions.at(instruction.operands.front())
                                    : nullptr;
                            const Type* bound = !expansion ? boundPack(instruction.targetType, bindings) : nullptr;
                            const std::size_t packSize = expansion ? expansion->types.size()
                                                         : bound   ? bound->arguments.size()
                                                                   : 0;
                            if (instruction.selector == "Size" && (expansion || bound))
                            {
                                instruction.opcode = Opcode::Constant;
                                instruction.operands.clear();
                                instruction.signatureTypes.clear();
                                instruction.intrinsicFamily = IntrinsicFamily::None;
                                instruction.targetType = {};
                                instruction.literal = static_cast<std::uint64_t>(packSize);
                                instructions.push_back(std::move(instruction));
                                continue;
                            }
                            if (instruction.selector == "Array" && expansion)
                            {
                                instruction.operands = expansion->values;
                                instruction.signatureTypes = expansion->types;
                                Type array = module_.types.get(instruction.resultType);
                                if (array.kind == TypeKind::Array)
                                {
                                    array.staticExtent = expansion->types.size();
                                    array.extentParameter = {};
                                    instruction.resultType = module_.types.intern(std::move(array));
                                }
                                specializedValues[instruction.result] = instruction.resultType;
                                instructions.push_back(std::move(instruction));
                                continue;
                            }
                            if (expansion)
                            {
                                const auto element =
                                    sema::generic_support::tryParsePackElementBindingName(instruction.selector);
                                const auto index = element ? sema::generic_support::tryResolveConcretePackElementIndex(
                                                                 *element, expansion->values.size())
                                                           : std::nullopt;
                                if (!index)
                                {
                                    fail("Concrete parameter-pack element index could not be resolved.",
                                         instruction.source);
                                    return false;
                                }
                                instruction.opcode = Opcode::Copy;
                                instruction.operands = {expansion->values[*index]};
                                instruction.signatureTypes.clear();
                                instruction.intrinsicFamily = IntrinsicFamily::None;
                                instruction.targetType = {};
                                instruction.selector.clear();
                                instructions.push_back(std::move(instruction));
                                continue;
                            }
                        }
                        if ((instruction.opcode == Opcode::Copy || instruction.opcode == Opcode::Move) &&
                            instruction.operands.size() == 1 && expansions.contains(instruction.operands.front()))
                        {
                            const ExpandedPackValue source = expansions.at(instruction.operands.front());
                            ExpandedPackValue result{.types = source.types};
                            for (std::size_t index = 0; index < source.values.size(); ++index)
                            {
                                const Type& type = module_.types.get(source.types[index]);
                                if (instruction.opcode == Opcode::Copy && type.cleanup != CleanupKind::None)
                                {
                                    const ValueId copied{nextValue++};
                                    instructions.push_back(Instruction{.opcode = Opcode::Copy,
                                                                       .result = copied,
                                                                       .resultType = source.types[index],
                                                                       .operands = {source.values[index]},
                                                                       .resultOwnership = ValueOwnership::Owned,
                                                                       .source = instruction.source});
                                    result.values.push_back(copied);
                                }
                                else
                                {
                                    result.values.push_back(source.values[index]);
                                }
                            }
                            expansions[instruction.result] = std::move(result);
                            continue;
                        }
                        if ((instruction.opcode == Opcode::Drop || instruction.opcode == Opcode::Release) &&
                            instruction.operands.size() == 1 && expansions.contains(instruction.operands.front()))
                        {
                            const ExpandedPackValue& expansion = expansions.at(instruction.operands.front());
                            for (std::size_t index = 0; index < expansion.values.size(); ++index)
                            {
                                if (module_.types.get(expansion.types[index]).cleanup == CleanupKind::None)
                                    continue;
                                instructions.push_back(Instruction{.opcode = Opcode::Release,
                                                                   .operands = {expansion.values[index]},
                                                                   .source = instruction.source});
                            }
                            continue;
                        }

                        if (!instruction.expandedOperands.empty())
                        {
                            std::vector<ValueId> operands;
                            std::vector<TypeId> signatures;
                            bool valid = instruction.expandedOperands.size() == instruction.operands.size() &&
                                         instruction.signatureTypes.size() == instruction.operands.size();
                            for (std::size_t index = 0; valid && index < instruction.operands.size(); ++index)
                            {
                                const ValueId operand = instruction.operands[index];
                                if (!instruction.expandedOperands[index])
                                {
                                    valid = !expansions.contains(operand);
                                    operands.push_back(operand);
                                    signatures.push_back(instruction.signatureTypes[index]);
                                    continue;
                                }
                                const auto found = expansions.find(operand);
                                if (found == expansions.end())
                                {
                                    valid = false;
                                    break;
                                }
                                operands.insert(operands.end(), found->second.values.begin(),
                                                found->second.values.end());
                                signatures.insert(signatures.end(), found->second.types.begin(),
                                                  found->second.types.end());
                            }
                            if (!valid)
                            {
                                fail("Concrete parameter-pack expansion does not match its symbolic WIR operand.",
                                     instruction.source);
                                return false;
                            }
                            instruction.operands = std::move(operands);
                            instruction.signatureTypes = std::move(signatures);
                            instruction.expandedOperands.clear();
                        }
                        if (referencesPack(instruction))
                        {
                            fail("Concrete parameter pack is used without an expansion-aware WIR operation.",
                                 instruction.source);
                            return false;
                        }
                        instructions.push_back(std::move(instruction));
                    }
                    block.instructions = std::move(instructions);
                }
                return true;
            }

            void materializeOwnedLoads(Function& function)
            {
                bool requiresRewrite = false;
                for (BasicBlock& block : function.blocks)
                {
                    for (Instruction& instruction : block.instructions)
                    {
                        if (instruction.opcode != Opcode::Load || !instruction.result)
                            continue;
                        const Type& loaded = module_.types.get(instruction.resultType);
                        if (loaded.cleanup != CleanupKind::None)
                        {
                            requiresRewrite |= instruction.resultOwnership != ValueOwnership::Borrowed;
                            continue;
                        }
                        instruction.resultOwnership =
                            loaded.ownership == OwnershipModel::Borrowed  ? ValueOwnership::Borrowed
                            : loaded.ownership == OwnershipModel::Trivial ? ValueOwnership::Trivial
                                                                          : ValueOwnership::Owned;
                        if (instruction.resultOwnership != ValueOwnership::Borrowed)
                        {
                            instruction.borrowLifetime = BorrowLifetime::None;
                            instruction.borrowOrigin = {};
                        }
                    }
                }
                if (!requiresRewrite)
                    return;

                ValueId::ValueType nextValue = 0;
                const auto observe = [&](const ValueId value)
                {
                    if (value)
                        nextValue = std::max(nextValue, static_cast<ValueId::ValueType>(value.value() + 1));
                };
                for (const Parameter& parameter : function.parameters)
                    observe(parameter.id);
                for (const BasicBlock& block : function.blocks)
                {
                    for (const Parameter& parameter : block.parameters)
                        observe(parameter.id);
                    for (const Instruction& instruction : block.instructions)
                        observe(instruction.result);
                }

                for (BasicBlock& block : function.blocks)
                {
                    std::vector<Instruction> instructions;
                    instructions.reserve(block.instructions.size());
                    for (Instruction instruction : block.instructions)
                    {
                        const bool copyRequired =
                            instruction.opcode == Opcode::Load && instruction.result &&
                            instruction.resultOwnership != ValueOwnership::Borrowed &&
                            module_.types.get(instruction.resultType).cleanup != CleanupKind::None;
                        if (!copyRequired)
                        {
                            instructions.push_back(std::move(instruction));
                            continue;
                        }

                        const ValueId ownedResult = instruction.result;
                        const ValueId borrowedResult{nextValue++};
                        instruction.result = borrowedResult;
                        instruction.resultOwnership = ValueOwnership::Borrowed;
                        instruction.borrowLifetime = BorrowLifetime::Lexical;
                        instruction.borrowOrigin = instruction.operands.front();
                        instructions.push_back(std::move(instruction));
                        instructions.push_back(Instruction{.opcode = Opcode::Copy,
                                                           .result = ownedResult,
                                                           .resultType = instructions.back().resultType,
                                                           .operands = {borrowedResult},
                                                           .resultOwnership = ValueOwnership::Owned,
                                                           .source = instructions.back().source});
                    }
                    block.instructions = std::move(instructions);
                }
            }

            void substituteBody(Function& function, const Bindings& bindings)
            {
                if (!expandPackParameters(function, bindings))
                    return;
                Bindings cache;
                const auto replace = [&](TypeId id) { return substitute(id, bindings, cache); };
                function.returnType = replace(function.returnType);
                function.ownerType = replace(function.ownerType);
                function.genericParameters.clear();
                std::size_t valueCapacity = function.parameters.size();
                for (const BasicBlock& block : function.blocks)
                    valueCapacity += block.parameters.size() + block.instructions.size();
                std::unordered_map<ValueId, TypeId, IdHash> values;
                values.reserve(valueCapacity);
                const auto parameter = [&](Parameter& p)
                {
                    p.type = replace(p.type);
                    p.ownership = ownership(p.type, p.ownership);
                    if (p.ownership != ValueOwnership::Borrowed)
                        p.borrowLifetime = BorrowLifetime::None;
                    values[p.id] = p.type;
                };
                for (Parameter& p : function.parameters)
                    parameter(p);
                Type callable = module_.types.get(function.callableType);
                callable.arguments.clear();
                const std::size_t hidden = function.captureParameterCount + (function.isMethod ? 1u : 0u);
                for (std::size_t index = hidden; index < function.parameters.size(); ++index)
                    callable.arguments.push_back(function.parameters[index].type);
                callable.arguments.push_back(function.returnType);
                function.callableType = module_.types.intern(std::move(callable));
                if (function.nativeBinding)
                {
                    std::vector<NativeAbiValue> nativeParameters;
                    for (auto value : function.nativeBinding->parameters)
                    {
                        if (const Type* pack = boundPack(value.type, bindings))
                        {
                            for (const TypeId type : pack->arguments)
                            {
                                value.type = type;
                                refreshNativeAbiValue(module_.types, value, false);
                                nativeParameters.push_back(value);
                            }
                            continue;
                        }
                        value.type = replace(value.type);
                        refreshNativeAbiValue(module_.types, value, false);
                        nativeParameters.push_back(value);
                    }
                    function.nativeBinding->parameters = std::move(nativeParameters);
                    function.nativeBinding->result.type = replace(function.nativeBinding->result.type);
                    refreshNativeAbiValue(module_.types, function.nativeBinding->result, true);
                    function.nativeBinding->stableKey += ":specialized:";
                    for (const auto argument : function.nativeBinding->templateArguments)
                        function.nativeBinding->stableKey += nativeAbiTypeKey(module_.types, argument) + ";";
                    std::ostringstream symbol;
                    symbol << "_wio_native_" << std::hex << stableModuleHash(function.nativeBinding->stableKey);
                    function.nativeBinding->thunkSymbol = symbol.str();
                }
                for (CaptureLayout& capture : function.captures)
                    capture.type = replace(capture.type);
                if (function.coroutine)
                    function.coroutine->resultType = replace(function.coroutine->resultType);
                for (auto& block : function.blocks)
                {
                    for (Parameter& p : block.parameters)
                        parameter(p);
                    for (auto& instruction : block.instructions)
                    {
                        instruction.resultType = replace(instruction.resultType);
                        instruction.targetType = replace(instruction.targetType);
                        if (instruction.opcode == Opcode::IntrinsicCall &&
                            instruction.intrinsicFamily == IntrinsicFamily::Pack && instruction.selector != "Size" &&
                            instruction.selector != "Array")
                        {
                            const Type& pack = module_.types.get(instruction.targetType);
                            const auto element =
                                sema::generic_support::tryParsePackElementBindingName(instruction.selector);
                            const auto index = element ? sema::generic_support::tryResolveConcretePackElementIndex(
                                                             *element, pack.arguments.size())
                                                       : std::nullopt;
                            if (!index)
                                fail("Concrete pack-storage element index could not be resolved.", instruction.source);
                            else
                                instruction.projectionIndex = static_cast<std::uint32_t>(*index);
                        }
                        if (instruction.opcode == Opcode::GenericConstant)
                        {
                            const Type& constant = module_.types.get(instruction.targetType);
                            bool valid = constant.kind == TypeKind::ConstValue && constant.arguments.size() == 1;
                            if (valid)
                            {
                                const TypeKind kind = module_.types.get(instruction.resultType).kind;
                                if (kind == TypeKind::Bool)
                                {
                                    valid = constant.name == "true" || constant.name == "false";
                                    instruction.literal = constant.name == "true";
                                }
                                else if (kind == TypeKind::String || kind == TypeKind::Text)
                                    instruction.literal = constant.name;
                                else if (kind == TypeKind::I8 || kind == TypeKind::I16 || kind == TypeKind::I32 ||
                                         kind == TypeKind::I64 || kind == TypeKind::ISize)
                                {
                                    std::int64_t value = 0;
                                    const auto parsed = std::from_chars(
                                        constant.name.data(), constant.name.data() + constant.name.size(), value);
                                    valid = parsed.ec == std::errc{} &&
                                            parsed.ptr == constant.name.data() + constant.name.size();
                                    const unsigned bits = kind == TypeKind::I8      ? 8
                                                          : kind == TypeKind::I16   ? 16
                                                          : kind == TypeKind::I32   ? 32
                                                          : kind == TypeKind::ISize ? sizeof(std::ptrdiff_t) * 8
                                                                                    : 64;
                                    if (bits < 64)
                                        valid &= value >= -(std::int64_t{1} << (bits - 1)) &&
                                                 value < (std::int64_t{1} << (bits - 1));
                                    instruction.literal = value;
                                }
                                else
                                {
                                    std::uint64_t value = 0;
                                    const auto parsed = std::from_chars(
                                        constant.name.data(), constant.name.data() + constant.name.size(), value);
                                    valid = parsed.ec == std::errc{} &&
                                            parsed.ptr == constant.name.data() + constant.name.size();
                                    const unsigned bits =
                                        kind == TypeKind::U8 || kind == TypeKind::Byte || kind == TypeKind::Char ? 8
                                        : kind == TypeKind::U16                                                  ? 16
                                        : kind == TypeKind::U32                                                  ? 32
                                        : kind == TypeKind::USize ? sizeof(std::size_t) * 8
                                                                  : 64;
                                    if (bits < 64)
                                        valid &= value < (std::uint64_t{1} << bits);
                                    instruction.literal = value;
                                }
                            }
                            if (!valid)
                                fail("Const generic argument has no representable concrete value.", instruction.source);
                            instruction.opcode = Opcode::Constant;
                        }
                        for (TypeId& type : instruction.signatureTypes)
                            type = replace(type);
                        if (instruction.opcode == Opcode::AnyBox)
                        {
                            instruction.targetType = canonicalAnyPayloadType(module_.types, instruction.targetType);
                            instruction.signatureTypes = {instruction.targetType};
                        }
                        std::vector<TypeId> genericArguments;
                        for (const TypeId argument : instruction.genericArguments)
                        {
                            if (const Type* pack = boundPack(argument, bindings))
                            {
                                genericArguments.insert(genericArguments.end(), pack->arguments.begin(),
                                                        pack->arguments.end());
                                continue;
                            }
                            genericArguments.push_back(replace(argument));
                        }
                        instruction.genericArguments = std::move(genericArguments);
                        if (instruction.result)
                        {
                            if (!(module_.types.get(instruction.resultType).kind == TypeKind::Reference &&
                                  instruction.resultOwnership == ValueOwnership::Trivial))
                                instruction.resultOwnership =
                                    ownership(instruction.resultType, instruction.resultOwnership);
                            if (instruction.resultOwnership != ValueOwnership::Borrowed)
                            {
                                instruction.borrowLifetime = BorrowLifetime::None;
                                instruction.borrowOrigin = {};
                            }
                            values[instruction.result] = instruction.resultType;
                        }
                    }
                }
                materializeOwnedLoads(function);
                std::unordered_map<ValueId, ValueId, IdHash> aliases;
                aliases.reserve(valueCapacity / 8 + 1);
                for (auto& block : function.blocks)
                {
                    std::erase_if(block.instructions,
                                  [&](Instruction& instruction)
                                  {
                                      if (instruction.opcode == Opcode::Copy &&
                                          module_.types.get(instruction.resultType).cleanup == CleanupKind::None)
                                      {
                                          aliases[instruction.result] = instruction.operands.front();
                                          return true;
                                      }
                                      if (instruction.opcode == Opcode::Move &&
                                          module_.types.get(instruction.resultType).cleanup == CleanupKind::None)
                                          instruction.opcode = Opcode::Load;
                                      if (instruction.opcode == Opcode::Replace &&
                                          module_.types.get(values.at(instruction.operands[1])).cleanup ==
                                              CleanupKind::None)
                                          instruction.opcode = Opcode::Store;
                                      if (instruction.opcode != Opcode::Drop && instruction.opcode != Opcode::Release)
                                          return false;
                                      TypeId type = values.at(instruction.operands.front());
                                      if (instruction.opcode == Opcode::Drop)
                                          type = module_.types.get(type).arguments.front();
                                      return module_.types.get(type).cleanup == CleanupKind::None;
                                  });
                }
                for (auto& block : function.blocks)
                    for (auto& instruction : block.instructions)
                    {
                        for (ValueId& operand : instruction.operands)
                            while (aliases.contains(operand))
                                operand = aliases.at(operand);
                        while (aliases.contains(instruction.borrowOrigin))
                            instruction.borrowOrigin = aliases.at(instruction.borrowOrigin);
                    }
            }

            FunctionId instantiate(const Instruction& request)
            {
                lastBindMismatch_.clear();
                const auto found = templates_.find(request.callee);
                if (found == templates_.end())
                    return request.callee;
                const Function& source = found->second;
                Bindings bindings;
                const bool hasGenericPack =
                    !source.genericParameters.empty() &&
                    module_.types.get(source.genericParameters.back()).kind == TypeKind::GenericParameterPack;
                const std::size_t fixedGenericCount =
                    source.genericParameters.size() - static_cast<std::size_t>(hasGenericPack);
                bool valid = hasGenericPack ? request.genericArguments.size() >= fixedGenericCount
                                            : request.genericArguments.size() <= source.genericParameters.size();
                std::string failureStage = valid ? std::string{} : "generic-argument-count";
                for (std::size_t i = 0; valid && i < fixedGenericCount && i < request.genericArguments.size(); ++i)
                    if (!openType(request.genericArguments[i]))
                    {
                        valid = bind(source.genericParameters[i], request.genericArguments[i], bindings);
                        if (!valid)
                            failureStage = "explicit-generic-argument";
                    }
                if (valid && hasGenericPack && request.genericArguments.size() > fixedGenericCount)
                {
                    Type pack{.kind = TypeKind::TypePack};
                    pack.arguments.insert(pack.arguments.end(), request.genericArguments.begin() + fixedGenericCount,
                                          request.genericArguments.end());
                    valid = std::ranges::none_of(pack.arguments,
                                                 [&](const TypeId argument) { return openType(argument); }) &&
                            bind(source.genericParameters.back(), module_.types.intern(std::move(pack)), bindings);
                }
                std::vector<TypeId> signature = request.signatureTypes;
                TypeId result = request.resultType ? request.resultType : module_.types.voidType();
                if (request.opcode == Opcode::ConstructObject || request.opcode == Opcode::ConstructComponent)
                {
                    Type receiver = module_.types.get(source.parameters.front().type);
                    receiver.arguments = {request.resultType};
                    signature.insert(signature.begin(), module_.types.intern(std::move(receiver)));
                    result = source.returnType;
                }
                if (request.opcode == Opcode::FunctionReference || request.opcode == Opcode::ClosureCreate)
                {
                    const Type callable = module_.types.get(request.resultType);
                    signature.clear();
                    if (request.opcode == Opcode::ClosureCreate)
                    {
                        for (std::size_t i = 0; i < request.signatureTypes.size(); ++i)
                        {
                            Type type = module_.types.get(source.parameters.at(i).type);
                            if (type.kind == TypeKind::Reference)
                            {
                                type.arguments = {request.signatureTypes[i]};
                                signature.push_back(module_.types.intern(std::move(type)));
                            }
                            else
                                signature.push_back(request.signatureTypes[i]);
                        }
                    }
                    signature.insert(signature.end(), callable.arguments.begin(), callable.arguments.end() - 1);
                    result = callable.arguments.back();
                }
                const auto packParameter =
                    std::ranges::find_if(source.parameters,
                                         [&](const Parameter& parameter)
                                         {
                                             const Type* type = module_.types.tryGet(parameter.type);
                                             return type && type->kind == TypeKind::GenericParameterPack;
                                         });
                if (packParameter == source.parameters.end())
                {
                    valid &= signature.size() == source.parameters.size();
                    if (!valid && failureStage.empty())
                        failureStage = "parameter-count";
                    for (std::size_t i = 0; valid && i < signature.size(); ++i)
                    {
                        valid = bind(source.parameters[i].type, signature[i], bindings);
                        if (!valid)
                            failureStage = "parameter-" + std::to_string(i);
                    }
                }
                else
                {
                    const std::size_t packIndex =
                        static_cast<std::size_t>(std::distance(source.parameters.begin(), packParameter));
                    valid &= std::next(packParameter) == source.parameters.end() && signature.size() >= packIndex;
                    for (std::size_t i = 0; valid && i < packIndex; ++i)
                        valid = bind(source.parameters[i].type, signature[i], bindings);
                    if (valid && !bindings.contains(packParameter->type))
                    {
                        const Type* existingPack =
                            signature.size() == packIndex + 1 ? module_.types.tryGet(signature[packIndex]) : nullptr;
                        if (existingPack &&
                            (existingPack->kind == TypeKind::TypePack || existingPack->kind == TypeKind::ValuePack ||
                             existingPack->kind == TypeKind::PackStorage))
                        {
                            valid = bind(packParameter->type, signature[packIndex], bindings);
                        }
                        else
                        {
                            Type pack{.kind = TypeKind::TypePack};
                            pack.arguments.insert(pack.arguments.end(), signature.begin() + packIndex, signature.end());
                            valid = bind(packParameter->type, module_.types.intern(std::move(pack)), bindings);
                        }
                    }
                }
                const bool resultBound = valid && bind(source.returnType, result, bindings);
                if (valid && !resultBound)
                    failureStage = "result";
                valid = resultBound;
                if (valid && hasGenericPack && !bindings.contains(source.genericParameters.back()))
                {
                    Type pack{.kind = TypeKind::TypePack};
                    valid = bind(source.genericParameters.back(), module_.types.intern(std::move(pack)), bindings);
                }
                for (TypeId p : source.genericParameters)
                    valid &= bindings.contains(p);
                for (const auto& [p, actual] : bindings)
                    valid &= !openType(actual);
                if (!valid)
                {
                    std::ostringstream details;
                    details << "Cannot materialize generic function '" << source.name
                            << "' from its pinned signature (generic arguments=" << request.genericArguments.size()
                            << ", generic parameters=" << source.genericParameters.size()
                            << ", signature=" << signature.size() << ", parameters=" << source.parameters.size()
                            << ", bindings=" << bindings.size() << ", stage=" << failureStage;
                    for (std::size_t index = 0; index < std::min(signature.size(), source.parameters.size()); ++index)
                        details << ", p" << index << "=!t" << source.parameters[index].type.value() << ':'
                                << typeKindName(module_.types.get(source.parameters[index].type).kind) << "->!t"
                                << signature[index].value() << ':'
                                << typeKindName(module_.types.get(signature[index]).kind) << '['
                                << nativeAbiTypeKey(module_.types, source.parameters[index].type) << "->"
                                << nativeAbiTypeKey(module_.types, signature[index]) << ']';
                    if (!lastBindMismatch_.empty())
                        details << ", mismatch=" << lastBindMismatch_;
                    details << ").";
                    fail(details.str(), request.source);
                    return request.callee;
                }
                std::ostringstream key;
                key << source.id.value();
                for (const auto& [p, actual] : bindings)
                    key << ':' << p.value() << '=' << nativeAbiTypeKey(module_.types, actual);
                if (const auto it = instances_.find(key.str()); it != instances_.end())
                    return it->second;
                if (instanceCounts_[source.id] >= maximumBodies_)
                {
                    diagnostics_.push_back({"WIR3101",
                                            "Generic materialization of '" + source.name +
                                                "' exceeded its body limit (" + std::to_string(maximumBodies_) +
                                                "); possible expanding polymorphic recursion.",
                                            request.source});
                    return request.callee;
                }
                const FunctionId id{nextId_++};
                instances_[key.str()] = id;
                instanceKeys_[id] = key.str();
                ++instanceCounts_[source.id];
                Function function = source;
                if (function.nativeBinding)
                {
                    for (TypeId parameter : source.genericParameters)
                    {
                        const TypeId argument = bindings.at(parameter);
                        const Type& type = module_.types.get(argument);
                        if (type.kind == TypeKind::TypePack || type.kind == TypeKind::ValuePack)
                        {
                            function.nativeBinding->templateArguments.insert(
                                function.nativeBinding->templateArguments.end(), type.arguments.begin(),
                                type.arguments.end());
                        }
                        else
                        {
                            function.nativeBinding->templateArguments.push_back(argument);
                        }
                    }
                }
                function.id = id;
                function.genericOrigin = source.id;
                function.specializationKey = key.str();
                for (const auto& [p, actual] : bindings)
                    function.specializationArguments.push_back(actual);
                function.name += "$specialized." + key.str();
                substituteBody(function, bindings);
                if (openFunction(function))
                    fail("Generic function still contains an open signature after substitution: " + source.name,
                         request.source);
                module_.functions.push_back(std::move(function));
                return id;
            }
        };
    } // namespace

    std::vector<SpecializationDiagnostic> GenericSpecializer::specialize(typed::Module& module) const
    {
        return Materializer{module, maximumBodies_}.run();
    }
} // namespace wio::wir
