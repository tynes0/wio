#include "wio/sema/analyzer.h"
#include "wio/ast/application_syntax.h"
#include "wio/common/logger.h"
#include "wio/sema/type_queries.h"

#include <functional>

namespace wio::sema
{
    void SemanticAnalyzer::resolveApplications(Program& program)
    {
        std::unordered_set<const Type*> systemTypes;
        std::function<void(Statement&)> collectSystems = [&](Statement& statement)
        {
            if (auto* component = statement.as<ComponentDeclaration>())
            {
                if (component->attributeTargetOverride == "system")
                    if (auto type = component->name->refType.Lock())
                        systemTypes.insert(type.Get());
            }
            else if (auto* group = statement.as<DeclarationGroup>())
            {
                for (auto& declaration : group->declarations)
                    collectSystems(*declaration);
            }
            else if (auto* realm = statement.as<RealmDeclaration>())
            {
                for (auto& declaration : realm->statements)
                    collectSystems(*declaration);
            }
            else if (auto* scoped = statement.as<UsingAttributeStatement>(); scoped && scoped->body)
            {
                collectSystems(*scoped->body);
            }
        };
        for (auto& statement : program.statements)
            collectSystems(*statement);

        std::function<void(Statement&)> lower = [&](Statement& statement)
        {
            if (auto* group = statement.as<DeclarationGroup>())
            {
                if (auto syntax = group->application; syntax && !syntax->lowered)
                {
                    std::vector<std::string> ownedSystems;
                    std::unordered_set<std::string> resources;
                    auto componentSymbol = syntax->component->name->referencedSymbol.Lock();
                    if (!componentSymbol || !componentSymbol->innerScope)
                        return;
                    const size_t sourceFieldCount = syntax->component->members.size();
                    for (const auto& member : syntax->component->members)
                    {
                        auto* field = member.declaration->as<VariableDeclaration>();
                        if (!field || !field->name)
                            continue;
                        const auto& name = field->name->token.value;
                        auto symbol = field->name->referencedSymbol.Lock();
                        auto type = type_queries::unwrapAliasType(symbol ? symbol->type : nullptr);
                        const bool isSystem = type && systemTypes.contains(type.Get());
                        const auto ownership = syntax->fieldOwnership.at(name);
                        if (ownership == ApplicationFieldOwnership::System && !isSystem)
                        {
                            WIO_LOG_ADD_ERROR(field->location(),
                                              "Application system field '{}' must have a system type.", name);
                        }
                        if (isSystem)
                            ownedSystems.push_back(name);
                        else
                            resources.insert(name);
                        // Preserve the existing dual role: an explicitly
                        // borrowable resource can also be an owned system.
                        if (ownership == ApplicationFieldOwnership::Resource)
                            resources.insert(name);
                    }
                    syntax->lower(*group, ownedSystems, resources);

                    // Source fields already own stable symbols. Register only
                    // synthesized control fields and Entry, never the component twice.
                    const auto outerScope = currentScope_;
                    currentScope_ = componentSymbol->innerScope;
                    for (size_t index = sourceFieldCount; index < syntax->component->members.size(); ++index)
                        syntax->component->members[index].declaration->accept(*this);
                    currentScope_ = outerScope;
                    for (size_t index = 1; index < group->declarations.size(); ++index)
                        group->declarations[index]->accept(*this);
                    return;
                }
                for (auto& declaration : group->declarations)
                    lower(*declaration);
            }
            else if (auto* realm = statement.as<RealmDeclaration>())
            {
                auto symbol = realm->name->referencedSymbol.Lock();
                if (!symbol || !symbol->innerScope)
                    return;
                const auto outerScope = currentScope_;
                currentScope_ = symbol->innerScope;
                currentNamespacePath_.push_back(realm->name->token.value);
                for (auto& declaration : realm->statements)
                    lower(*declaration);
                currentNamespacePath_.pop_back();
                currentScope_ = outerScope;
            }
            else if (auto* scoped = statement.as<UsingAttributeStatement>(); scoped && scoped->body)
            {
                lower(*scoped->body);
            }
        };
        collectingDeclarationNames_ = true;
        for (auto& statement : program.statements)
            lower(*statement);
        collectingDeclarationNames_ = false;
        resolvePendingDeclarations();
    }
} // namespace wio::sema
