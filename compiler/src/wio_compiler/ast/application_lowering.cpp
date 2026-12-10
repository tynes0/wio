#include "wio/ast/application_syntax.h"
#include "wio/common/exception.h"
#include "wio/common/logger.h"

#include <algorithm>
#include <ranges>

namespace wio
{
    using namespace common;
    namespace
    {
        [[noreturn]] void utError(const std::string& message, Location location)
        {
            WIO_LOG_ADD_ERROR(location, message);
            throw UnexpectedTokenError(message.c_str(), location);
        }
    } // namespace

    void ParsedApplication::lower(DeclarationGroup& group, const std::vector<std::string>& ownedSystems,
                                  const std::unordered_set<std::string>& applicationResources)
    {
        const Token applicationNameToken = component->name->token;
        auto& fields = component->members;
        auto makeType = [&](TokenType type, std::string value)
        {
            Token token{.type = type, .value = std::move(value), .loc = startToken.loc};
            return makeNodePtr<TypeSpecifier>(std::move(token), std::vector<NodePtr<TypeSpecifier>>{}, nullptr, 0,
                                              false, false, false, startToken.loc);
        };
        auto makeIdentifier = [&](std::string value)
        {
            return makeNodePtr<Identifier>(
                Token{.type = TokenType::identifier, .value = std::move(value), .loc = startToken.loc});
        };
        auto makeMember = [&](NodePtr<Expression> object, std::string name)
        {
            return makeNodePtr<MemberAccessExpression>(std::move(object), makeIdentifier(std::move(name)),
                                                       TokenType::opDot, startToken.loc);
        };
        auto makeAppIdentifier = [&]() -> NodePtr<Expression> { return makeIdentifier("__application"); };
        auto makeAppCall = [&](std::string method, std::vector<NodePtr<Expression>> arguments = {})
        {
            return makeNodePtr<FunctionCallExpression>(makeMember(makeAppIdentifier(), std::move(method)),
                                                       std::vector<NodePtr<TypeSpecifier>>{}, std::move(arguments),
                                                       false, false, startToken.loc);
        };
        auto makeAsyncRuntimeCall = [&](std::string method)
        {
            auto stdNamespace = makeNodePtr<MemberAccessExpression>(makeIdentifier("std"), makeIdentifier("async"),
                                                                    TokenType::opScope, startToken.loc);
            auto function = makeNodePtr<MemberAccessExpression>(
                std::move(stdNamespace), makeIdentifier(std::move(method)), TokenType::opScope, startToken.loc);
            return makeNodePtr<FunctionCallExpression>(std::move(function), std::vector<NodePtr<TypeSpecifier>>{},
                                                       std::vector<NodePtr<Expression>>{}, false, false,
                                                       startToken.loc);
        };

        auto findApplicationMethod = [&](const std::string& name) -> FunctionDeclaration*
        {
            const auto found =
                std::ranges::find_if(applicationMethods, [&](const NodePtr<FunctionDeclaration>& method)
                                     { return method && method->name && method->name->token.value == name; });
            return found == applicationMethods.end() ? nullptr : found->Get();
        };
        auto makeSelfMethodCallStatement = [&](const std::string& methodName,
                                               std::vector<NodePtr<Expression>> arguments = {}) -> NodePtr<Statement>
        {
            auto methodAccess =
                makeNodePtr<MemberAccessExpression>(makeNodePtr<SelfExpression>(startToken.loc),
                                                    makeIdentifier(methodName), TokenType::opDot, startToken.loc);
            auto call =
                makeNodePtr<FunctionCallExpression>(std::move(methodAccess), std::vector<NodePtr<TypeSpecifier>>{},
                                                    std::move(arguments), false, false, startToken.loc);
            return makeNodePtr<ExpressionStatement>(std::move(call), startToken.loc);
        };
        auto makeLifecycleForwarder = [&](const std::string& lifecycle, const std::string& targetName,
                                          const bool forwardCall) -> NodePtr<FunctionDeclaration>
        {
            const std::string methodName =
                lifecycle == "start" ? "Start" : (lifecycle == "update" ? "Update" : "Close");
            std::vector<Parameter> parameters;
            if (lifecycle == "update")
                parameters.emplace_back(makeIdentifier("_wio_deltaSeconds"), makeType(TokenType::kwF64, "f64"), nullptr,
                                        false);

            std::vector<NodePtr<Statement>> statements;
            if (forwardCall)
            {
                std::vector<NodePtr<Expression>> arguments;
                const auto* target = findApplicationMethod(targetName);
                if (lifecycle == "update" && target && !target->parameters.empty())
                    arguments.push_back(makeIdentifier("_wio_deltaSeconds"));
                statements.push_back(makeSelfMethodCallStatement(targetName, std::move(arguments)));
            }
            auto forwarder = makeNodePtr<FunctionDeclaration>(
                std::vector<NodePtr<AttributeStatement>>{}, makeIdentifier(methodName),
                std::vector<NodePtr<Identifier>>{}, false, std::move(parameters), nullptr, nullptr, nullptr,
                makeNodePtr<BlockStatement>(std::move(statements), startToken.loc), startToken.loc);
            forwarder->attributeTargetOverride = "handler";
            return forwarder;
        };

        for (const std::string lifecycle : {"start", "update", "close"})
        {
            const auto binding = lifecycleBindings.find(lifecycle);
            if (binding == lifecycleBindings.end())
                continue;
            const bool forwardCall = lifecycle != "update" || !customUpdateScheduled;
            handlers.emplace(lifecycle, makeLifecycleForwarder(lifecycle, binding->second, forwardCall));
        }

        if (canonicalSchedule)
        {
            std::vector<ParsedApplicationStage> canonicalStages;
            canonicalStages.reserve(ownedSystems.size() + scheduleStages.size() + 1u);
            for (const auto& systemName : ownedSystems)
            {
                ParsedApplicationStage systemStage;
                systemStage.name = systemName;
                ParsedApplicationStage::Run run;
                run.target = systemName;
                run.method = "Update";
                run.acceptsDelta = true;
                systemStage.runs.push_back(std::move(run));
                canonicalStages.push_back(std::move(systemStage));
            }
            for (auto& stage : scheduleStages)
                canonicalStages.push_back(std::move(stage));
            scheduleStages = std::move(canonicalStages);

            const bool updateAlreadyScheduled = std::ranges::any_of(
                scheduleStages,
                [](const ParsedApplicationStage& stage)
                {
                    return std::ranges::any_of(stage.runs, [](const ParsedApplicationStage::Run& run)
                                               { return run.inlineApplicationUpdate; });
                });
            if (!updateAlreadyScheduled && !customUpdateScheduled)
            {
                ParsedApplicationStage updateStage;
                updateStage.name = "Update";
                ParsedApplicationStage::Run run;
                run.target = "self";
                run.method = "Update";
                run.inlineApplicationUpdate = true;
                run.acceptsDelta = true;
                updateStage.runs.push_back(std::move(run));
                scheduleStages.push_back(std::move(updateStage));
            }
        }

        std::vector<size_t> orderedStageIndices;
        if (hasExplicitSchedule)
        {
            std::unordered_map<std::string, size_t> stageByName;
            size_t selfRunCount = 0;
            for (size_t index = 0; index < scheduleStages.size(); ++index)
            {
                if (!stageByName.emplace(scheduleStages[index].name, index).second)
                    utError("Application stage '" + scheduleStages[index].name + "' is declared more than once.",
                            startToken.loc);
            }
            for (const auto& stage : scheduleStages)
            {
                if (stage.after.has_value() && !stageByName.contains(*stage.after))
                    utError("Schedule stage '" + stage.name + "' depends on unknown stage '" + *stage.after + "'.",
                            startToken.loc);
                for (const auto& run : stage.runs)
                {
                    if (run.target == "self" && run.inlineApplicationUpdate)
                    {
                        ++selfRunCount;
                        if (!run.resourceArguments.empty())
                            utError("A scheduled 'self.update' run does not accept resource arguments.",
                                    startToken.loc);
                    }
                    if (run.target != "self" && std::ranges::find(ownedSystems, run.target) == ownedSystems.end())
                        utError("Schedule stage '" + stage.name + "' runs unknown application system '" + run.target +
                                    "'.",
                                startToken.loc);
                    std::unordered_set<std::string> seenResources;
                    for (const auto& resourceName : run.resourceNames)
                    {
                        if (!applicationResources.contains(resourceName))
                            utError("Schedule stage '" + stage.name + "' borrows unknown application resource '" +
                                        resourceName + "'.",
                                    startToken.loc);
                        if (!seenResources.insert(resourceName).second)
                            utError("Schedule stage '" + stage.name + "' borrows application resource '" +
                                        resourceName + "' more than once for one run.",
                                    startToken.loc);
                    }
                }
            }
            if (selfRunCount > 1)
                utError("An application schedule may run 'self.update' at most once per frame graph.", startToken.loc);

            std::unordered_set<std::string> emittedStages;
            while (orderedStageIndices.size() < scheduleStages.size())
            {
                bool progressed = false;
                for (size_t index = 0; index < scheduleStages.size(); ++index)
                {
                    const auto& stage = scheduleStages[index];
                    if (emittedStages.contains(stage.name))
                        continue;
                    if (stage.after.has_value() && !emittedStages.contains(*stage.after))
                        continue;
                    emittedStages.insert(stage.name);
                    orderedStageIndices.push_back(index);
                    progressed = true;
                }
                if (!progressed)
                    utError("Application schedule dependencies contain a cycle.", startToken.loc);
            }
        }

        if (!handlers.contains("update"))
            utError("An application must declare exactly one 'on update' handler.", startToken.loc);

        auto addControlField = [&](std::string name, NodePtr<TypeSpecifier> type, NodePtr<Expression> initializer)
        {
            fields.push_back(ComponentMember{.attributes = {},
                                             .access = AccessModifier::Public,
                                             .declaration = makeNodePtr<VariableDeclaration>(
                                                 std::vector<NodePtr<AttributeStatement>>{}, Mutability::Mutable,
                                                 makeIdentifier(std::move(name)), std::move(type),
                                                 std::move(initializer), false, startToken.loc)});
        };
        addControlField(
            "__exitRequested", makeType(TokenType::kwBool, "bool"),
            makeNodePtr<BoolLiteral>(Token{.type = TokenType::kwFalse, .value = "false", .loc = startToken.loc}));
        addControlField(
            "__exitCode", makeType(TokenType::kwI32, "i32"),
            makeNodePtr<IntegerLiteral>(Token{.type = TokenType::integerLiteral, .value = "0", .loc = startToken.loc}));
        for (const auto& systemName : ownedSystems)
        {
            addControlField(
                "__started_" + systemName, makeType(TokenType::kwBool, "bool"),
                makeNodePtr<BoolLiteral>(Token{.type = TokenType::kwFalse, .value = "false", .loc = startToken.loc}));
        }
        for (const size_t stageIndex : orderedStageIndices)
        {
            const auto& stage = scheduleStages[stageIndex];
            if (!stage.fixed)
                continue;
            addControlField("__fixed_" + stage.name, makeType(TokenType::kwF64, "f64"),
                            makeNodePtr<FloatLiteral>(
                                Token{.type = TokenType::floatLiteral, .value = "0.0", .loc = startToken.loc}));
        }

        auto addReceiver = [&](NodePtr<FunctionDeclaration>& method)
        {
            auto receiverInner = makeNodePtr<TypeSpecifier>(applicationNameToken, std::vector<NodePtr<TypeSpecifier>>{},
                                                            nullptr, 0, false, false, false, startToken.loc);
            Token refToken{.type = TokenType::kwRef, .value = "ref", .loc = startToken.loc};
            std::vector<NodePtr<TypeSpecifier>> generics;
            generics.push_back(std::move(receiverInner));
            auto receiverType = makeNodePtr<TypeSpecifier>(std::move(refToken), std::move(generics), nullptr, 0, true,
                                                           true, false, startToken.loc);
            method->parameters.insert(method->parameters.begin(),
                                      Parameter(makeIdentifier("_wio_self"), std::move(receiverType), nullptr, false));
            method->isExtensionMethod = true;
            method->extensionMutableReceiver = true;
            method->extensionMemberName = method->name->token.value;
        };

        std::vector<ExtensionMember> extensionMembers;

        for (auto& method : applicationMethods)
        {
            addReceiver(method);
            extensionMembers.push_back(ExtensionMember{
                .access = AccessModifier::Public, .mutableReceiver = true, .method = std::move(method)});
        }

        std::vector<NodePtr<Statement>> firstExitStatements;
        firstExitStatements.push_back(makeNodePtr<ExpressionStatement>(
            makeNodePtr<AssignmentExpression>(
                makeMember(makeNodePtr<SelfExpression>(startToken.loc), "__exitRequested"),
                Token{.type = TokenType::opAssign, .value = "=", .loc = startToken.loc},
                makeNodePtr<BoolLiteral>(Token{.type = TokenType::kwTrue, .value = "true", .loc = startToken.loc})),
            startToken.loc));
        firstExitStatements.push_back(makeNodePtr<ExpressionStatement>(
            makeNodePtr<AssignmentExpression>(makeMember(makeNodePtr<SelfExpression>(startToken.loc), "__exitCode"),
                                              Token{.type = TokenType::opAssign, .value = "=", .loc = startToken.loc},
                                              makeIdentifier("code")),
            startToken.loc));
        std::vector<Parameter> exitParameters;
        exitParameters.emplace_back(makeIdentifier("code"), makeType(TokenType::kwI32, "i32"), nullptr, false);
        auto firstExitCondition =
            makeNodePtr<UnaryExpression>(Token{.type = TokenType::opLogicalNot, .value = "!", .loc = startToken.loc},
                                         makeMember(makeNodePtr<SelfExpression>(startToken.loc), "__exitRequested"),
                                         UnaryExpression::UnaryOperatorType::Prefix, startToken.loc);
        std::vector<NodePtr<Statement>> exitStatements;
        exitStatements.push_back(makeNodePtr<IfStatement>(
            std::move(firstExitCondition), makeNodePtr<BlockStatement>(std::move(firstExitStatements), startToken.loc),
            nullptr, Token::invalid(), startToken.loc));
        auto exitMethod = makeNodePtr<FunctionDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, makeIdentifier("Exit"), std::vector<NodePtr<Identifier>>{},
            false, std::move(exitParameters), nullptr, nullptr, nullptr,
            makeNodePtr<BlockStatement>(std::move(exitStatements), startToken.loc), startToken.loc);
        addReceiver(exitMethod);
        extensionMembers.push_back(ExtensionMember{
            .access = AccessModifier::Public, .mutableReceiver = true, .method = std::move(exitMethod)});

        for (const std::string lifecycle : {"start", "update", "close"})
        {
            NodePtr<FunctionDeclaration> method;
            if (auto iterator = handlers.find(lifecycle); iterator != handlers.end())
                method = std::move(iterator->second);
            else
            {
                const std::string methodName = lifecycle == "start" ? "Start" : "Close";
                std::vector<Parameter> defaultParameters;
                if (lifecycle == "update")
                    defaultParameters.emplace_back(makeIdentifier("_wio_deltaSeconds"),
                                                   makeType(TokenType::kwF64, "f64"), nullptr, false);
                method = makeNodePtr<FunctionDeclaration>(
                    std::vector<NodePtr<AttributeStatement>>{}, makeIdentifier(methodName),
                    std::vector<NodePtr<Identifier>>{}, false, std::move(defaultParameters), nullptr, nullptr, nullptr,
                    makeNodePtr<BlockStatement>(std::vector<NodePtr<Statement>>{}, startToken.loc), startToken.loc);
            }

            auto makeSystemCallStatement = [&](const std::string& systemName, const std::string& methodName,
                                               std::vector<NodePtr<Expression>> resourceArguments = {})
            {
                auto systemAccess =
                    makeNodePtr<MemberAccessExpression>(makeNodePtr<SelfExpression>(startToken.loc),
                                                        makeIdentifier(systemName), TokenType::opDot, startToken.loc);
                auto methodAccess = makeNodePtr<MemberAccessExpression>(
                    std::move(systemAccess), makeIdentifier(methodName), TokenType::opDot, startToken.loc);
                std::vector<NodePtr<Expression>> callArguments;
                if (lifecycle == "update")
                {
                    const std::string deltaName = method->parameters.empty() || !method->parameters.front().name
                                                      ? "_wio_deltaSeconds"
                                                      : method->parameters.front().name->token.value;
                    callArguments.push_back(makeIdentifier(deltaName));
                }
                for (auto& argument : resourceArguments)
                    callArguments.push_back(std::move(argument));
                auto call =
                    makeNodePtr<FunctionCallExpression>(std::move(methodAccess), std::vector<NodePtr<TypeSpecifier>>{},
                                                        std::move(callArguments), false, false, startToken.loc);
                return makeNodePtr<ExpressionStatement>(std::move(call), startToken.loc);
            };
            auto makeSystemStartedAssignment = [&](const std::string& systemName, const bool started)
            {
                return makeNodePtr<ExpressionStatement>(
                    makeNodePtr<AssignmentExpression>(
                        makeMember(makeNodePtr<SelfExpression>(startToken.loc), "__started_" + systemName),
                        Token{.type = TokenType::opAssign, .value = "=", .loc = startToken.loc},
                        makeNodePtr<BoolLiteral>(Token{.type = started ? TokenType::kwTrue : TokenType::kwFalse,
                                                       .value = started ? "true" : "false",
                                                       .loc = startToken.loc})),
                    startToken.loc);
            };
            auto makeSystemCloseStatement = [&](const std::string& systemName)
            {
                std::vector<NodePtr<Statement>> closeStatements;
                closeStatements.push_back(makeSystemCallStatement(systemName, "Close"));
                closeStatements.push_back(makeSystemStartedAssignment(systemName, false));
                return makeNodePtr<IfStatement>(
                    makeMember(makeNodePtr<SelfExpression>(startToken.loc), "__started_" + systemName),
                    makeNodePtr<BlockStatement>(std::move(closeStatements), startToken.loc), nullptr, Token::invalid(),
                    startToken.loc);
            };
            if (auto block = method->body.As<BlockStatement>(); block)
            {
                const std::string methodName =
                    lifecycle == "start" ? "Start" : (lifecycle == "update" ? "Update" : "Close");
                if (lifecycle == "update" && hasExplicitSchedule)
                {
                    std::vector<NodePtr<Statement>> userUpdateStatements = std::move(block->statements);
                    std::vector<NodePtr<Statement>> scheduledStatements;
                    const std::string deltaName = method->parameters.empty() || !method->parameters.front().name
                                                      ? "_wio_deltaSeconds"
                                                      : method->parameters.front().name->token.value;

                    auto makeAccumulator = [&](const std::string& stageName) -> NodePtr<Expression>
                    { return makeMember(makeNodePtr<SelfExpression>(startToken.loc), "__fixed_" + stageName); };
                    auto makeStep = [&](const double hz) -> NodePtr<Expression>
                    {
                        return makeNodePtr<FloatLiteral>(Token{
                            .type = TokenType::floatLiteral, .value = std::to_string(1.0 / hz), .loc = startToken.loc});
                    };

                    for (const size_t stageIndex : orderedStageIndices)
                    {
                        auto& stage = scheduleStages[stageIndex];
                        std::vector<NodePtr<Statement>> stageStatements;
                        for (auto& run : stage.runs)
                        {
                            if (run.inlineApplicationUpdate)
                            {
                                for (auto& statement : userUpdateStatements)
                                    stageStatements.push_back(std::move(statement));
                                userUpdateStatements.clear();
                            }
                            else if (run.target == "self")
                            {
                                std::vector<NodePtr<Expression>> arguments;
                                if (run.acceptsDelta)
                                {
                                    arguments.push_back(stage.fixed ? makeStep(stage.hz) : makeIdentifier(deltaName));
                                }
                                stageStatements.push_back(
                                    makeSelfMethodCallStatement(run.method, std::move(arguments)));
                            }
                            else
                            {
                                stageStatements.push_back(
                                    makeSystemCallStatement(run.target, "Update", std::move(run.resourceArguments)));
                            }
                        }

                        if (!stage.fixed)
                        {
                            for (auto& statement : stageStatements)
                                scheduledStatements.push_back(std::move(statement));
                            continue;
                        }

                        scheduledStatements.push_back(makeNodePtr<ExpressionStatement>(
                            makeNodePtr<AssignmentExpression>(
                                makeAccumulator(stage.name),
                                Token{.type = TokenType::opPlusAssign, .value = "+=", .loc = startToken.loc},
                                makeIdentifier(deltaName), startToken.loc),
                            startToken.loc));
                        stageStatements.push_back(makeNodePtr<ExpressionStatement>(
                            makeNodePtr<AssignmentExpression>(
                                makeAccumulator(stage.name),
                                Token{.type = TokenType::opMinusAssign, .value = "-=", .loc = startToken.loc},
                                makeStep(stage.hz), startToken.loc),
                            startToken.loc));
                        auto fixedCondition = makeNodePtr<BinaryExpression>(
                            makeAccumulator(stage.name),
                            Token{.type = TokenType::opGreaterEqual, .value = ">=", .loc = startToken.loc},
                            makeStep(stage.hz), startToken.loc);
                        scheduledStatements.push_back(makeNodePtr<WhileStatement>(
                            std::move(fixedCondition),
                            makeNodePtr<BlockStatement>(std::move(stageStatements), startToken.loc), startToken.loc));
                    }
                    block->statements = std::move(scheduledStatements);
                }
                else if (lifecycle == "start" && !ownedSystems.empty())
                {
                    for (const auto& systemName : ownedSystems)
                    {
                        block->statements.push_back(makeSystemCallStatement(systemName, methodName));
                        block->statements.push_back(makeSystemStartedAssignment(systemName, true));
                    }
                }
                else if (!ownedSystems.empty())
                {
                    std::vector<NodePtr<Statement>> calls;
                    if (lifecycle == "close")
                    {
                        for (auto iterator = ownedSystems.rbegin(); iterator != ownedSystems.rend(); ++iterator)
                            calls.push_back(makeSystemCloseStatement(*iterator));
                    }
                    else
                    {
                        for (const auto& systemName : ownedSystems)
                            calls.push_back(makeSystemCallStatement(systemName, methodName));
                    }
                    calls.insert(calls.end(), block->statements.begin(), block->statements.end());
                    block->statements = std::move(calls);
                }
            }
            addReceiver(method);
            extensionMembers.push_back(ExtensionMember{
                .access = AccessModifier::Public, .mutableReceiver = true, .method = std::move(method)});
        }

        auto targetType = makeNodePtr<TypeSpecifier>(applicationNameToken, std::vector<NodePtr<TypeSpecifier>>{},
                                                     nullptr, 0, false, false, false, startToken.loc);
        auto extension = makeNodePtr<ExtensionDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, makeIdentifier(applicationNameToken.value + "Lifecycle"),
            std::move(targetType), std::move(extensionMembers), startToken.loc);

        std::vector<NodePtr<Statement>> entryStatements;
        entryStatements.push_back(makeNodePtr<ExpressionStatement>(makeAsyncRuntimeCall("BindMain"), startToken.loc));
        std::vector<NodePtr<Expression>> noArguments;
        auto constructorCall = makeNodePtr<FunctionCallExpression>(
            makeIdentifier(applicationNameToken.value), std::vector<NodePtr<TypeSpecifier>>{}, std::move(noArguments),
            false, false, startToken.loc);
        entryStatements.push_back(makeNodePtr<VariableDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, Mutability::Mutable, makeIdentifier("__application"), nullptr,
            std::move(constructorCall), false, startToken.loc));
        entryStatements.push_back(makeNodePtr<ExpressionStatement>(makeAppCall("Start"), startToken.loc));
        entryStatements.push_back(makeNodePtr<ExpressionStatement>(makeAsyncRuntimeCall("DrainMain"), startToken.loc));
        auto makeClockCall = [&]()
        {
            auto timeNamespace = makeNodePtr<MemberAccessExpression>(makeIdentifier("std"), makeIdentifier("time"),
                                                                     TokenType::opScope, startToken.loc);
            auto function = makeNodePtr<MemberAccessExpression>(
                std::move(timeNamespace), makeIdentifier("MonotonicNanoseconds"), TokenType::opScope, startToken.loc);
            return makeNodePtr<FunctionCallExpression>(std::move(function), std::vector<NodePtr<TypeSpecifier>>{},
                                                       std::vector<NodePtr<Expression>>{}, false, false,
                                                       startToken.loc);
        };
        entryStatements.push_back(makeNodePtr<VariableDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, Mutability::Mutable,
            makeIdentifier("__previousFrameNanoseconds"), nullptr, makeClockCall(), false, startToken.loc));
        auto condition =
            makeNodePtr<UnaryExpression>(Token{.type = TokenType::opLogicalNot, .value = "!", .loc = startToken.loc},
                                         makeMember(makeAppIdentifier(), "__exitRequested"),
                                         UnaryExpression::UnaryOperatorType::Prefix, startToken.loc);
        std::vector<NodePtr<Statement>> updateStatements;
        updateStatements.push_back(makeNodePtr<VariableDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, Mutability::Immutable,
            makeIdentifier("__currentFrameNanoseconds"), nullptr, makeClockCall(), false, startToken.loc));
        auto elapsed =
            makeNodePtr<BinaryExpression>(makeIdentifier("__currentFrameNanoseconds"),
                                          Token{.type = TokenType::opMinus, .value = "-", .loc = startToken.loc},
                                          makeIdentifier("__previousFrameNanoseconds"), startToken.loc);
        auto seconds = makeNodePtr<BinaryExpression>(
            makeNodePtr<FitExpression>(std::move(elapsed), makeType(TokenType::kwF64, "f64"), startToken.loc),
            Token{.type = TokenType::opSlash, .value = "/", .loc = startToken.loc},
            makeNodePtr<FloatLiteral>(
                Token{.type = TokenType::floatLiteral, .value = "1000000000.0", .loc = startToken.loc}),
            startToken.loc);
        updateStatements.push_back(makeNodePtr<VariableDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, Mutability::Immutable, makeIdentifier("__frameDeltaSeconds"),
            nullptr, std::move(seconds), false, startToken.loc));
        updateStatements.push_back(makeNodePtr<ExpressionStatement>(
            makeNodePtr<AssignmentExpression>(makeIdentifier("__previousFrameNanoseconds"),
                                              Token{.type = TokenType::opAssign, .value = "=", .loc = startToken.loc},
                                              makeIdentifier("__currentFrameNanoseconds"), startToken.loc),
            startToken.loc));
        updateStatements.push_back(makeNodePtr<ExpressionStatement>(makeAsyncRuntimeCall("DrainMain"), startToken.loc));
        std::vector<NodePtr<Expression>> entryUpdateArguments;
        entryUpdateArguments.push_back(makeIdentifier("__frameDeltaSeconds"));
        updateStatements.push_back(
            makeNodePtr<ExpressionStatement>(makeAppCall("Update", std::move(entryUpdateArguments)), startToken.loc));
        updateStatements.push_back(makeNodePtr<ExpressionStatement>(makeAsyncRuntimeCall("DrainMain"), startToken.loc));
        auto updateBody = makeNodePtr<BlockStatement>(std::move(updateStatements), startToken.loc);
        entryStatements.push_back(
            makeNodePtr<WhileStatement>(std::move(condition), std::move(updateBody), startToken.loc));
        entryStatements.push_back(makeNodePtr<ExpressionStatement>(makeAsyncRuntimeCall("DrainMain"), startToken.loc));
        entryStatements.push_back(makeNodePtr<ExpressionStatement>(makeAppCall("Close"), startToken.loc));
        entryStatements.push_back(makeNodePtr<ExpressionStatement>(makeAsyncRuntimeCall("DrainMain"), startToken.loc));
        entryStatements.push_back(
            makeNodePtr<ReturnStatement>(makeMember(makeAppIdentifier(), "__exitCode"), startToken.loc));
        auto entry = makeNodePtr<FunctionDeclaration>(
            std::vector<NodePtr<AttributeStatement>>{}, makeIdentifier("Entry"), std::vector<NodePtr<Identifier>>{},
            false, std::vector<Parameter>{}, makeType(TokenType::kwI32, "i32"), nullptr, nullptr,
            makeNodePtr<BlockStatement>(std::move(entryStatements), startToken.loc), startToken.loc);
        entry->isApplicationEntry = true;
        entry->applicationName = applicationNameToken.value;
        auto appendStageMetadata = [&](const ParsedApplicationStage& stage, const std::uint32_t order)
        {
            ApplicationStageMetadata metadata;
            metadata.name = stage.name;
            metadata.after = stage.after.value_or("");
            metadata.fixedHz = stage.fixed ? stage.hz : 0.0;
            metadata.order = order;
            metadata.fixed = stage.fixed;
            metadata.mainThread = stage.mainThread;
            metadata.legacyExplicit = !canonicalSchedule && hasExplicitSchedule;
            for (const auto& run : stage.runs)
            {
                metadata.containsApplication = metadata.containsApplication || run.target == "self";
                metadata.containsSystem = metadata.containsSystem || run.target != "self";
                metadata.runs.push_back(
                    ApplicationStageRunMetadata{.target = run.target,
                                                .method = run.method,
                                                .resourceNames = run.resourceNames,
                                                .inlineApplicationUpdate = run.inlineApplicationUpdate,
                                                .acceptsDelta = run.acceptsDelta});
            }
            entry->applicationStages.push_back(std::move(metadata));
        };
        if (hasExplicitSchedule)
        {
            for (std::uint32_t order = 0; order < orderedStageIndices.size(); ++order)
                appendStageMetadata(scheduleStages[orderedStageIndices[order]], order);
        }
        else
        {
            for (std::uint32_t order = 0; order < ownedSystems.size(); ++order)
            {
                ApplicationStageMetadata metadata;
                metadata.name = ownedSystems[order];
                metadata.order = order;
                metadata.containsSystem = true;
                metadata.runs.push_back(ApplicationStageRunMetadata{
                    .target = ownedSystems[order], .method = "Update", .acceptsDelta = true});
                entry->applicationStages.push_back(std::move(metadata));
            }
            ApplicationStageMetadata updateMetadata;
            updateMetadata.name = "Update";
            updateMetadata.order = static_cast<std::uint32_t>(entry->applicationStages.size());
            updateMetadata.containsApplication = true;
            updateMetadata.runs.push_back(ApplicationStageRunMetadata{
                .target = "self", .method = "Update", .inlineApplicationUpdate = true, .acceptsDelta = true});
            entry->applicationStages.push_back(std::move(updateMetadata));
        }

        std::vector<NodePtr<Statement>> declarations;
        declarations.push_back(component);
        declarations.push_back(std::move(extension));
        declarations.push_back(std::move(entry));
        group.declarations = std::move(declarations);
        lowered = true;
    }
} // namespace wio
