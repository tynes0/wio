#pragma once

#include "wio/ast/ast.h"
#include <optional>
#include <unordered_map>
#include <unordered_set>

namespace wio
{
    enum class ApplicationFieldOwnership
    {
        Automatic,
        System,
        Resource
    };

    struct ParsedApplicationStage
    {
        struct Run
        {
            std::string target;
            std::string method = "Update";
            std::vector<NodePtr<Expression>> resourceArguments;
            std::vector<std::string> resourceNames;
            bool inlineApplicationUpdate = false;
            bool acceptsDelta = true;
        };

        std::string name;
        std::optional<std::string> after;
        std::vector<Run> runs;
        bool fixed = false;
        bool mainThread = false;
        double hz = 0.0;
    };

    // Syntax is retained until semantic name/type resolution can classify fields.
    // Both backends consume the same lowered lifecycle and schedule AST.
    struct ParsedApplication
    {
        Token startToken;
        NodePtr<ComponentDeclaration> component;
        std::unordered_map<std::string, NodePtr<FunctionDeclaration>> handlers;
        std::vector<ParsedApplicationStage> scheduleStages;
        std::vector<NodePtr<FunctionDeclaration>> applicationMethods;
        std::unordered_map<std::string, std::string> lifecycleBindings;
        std::unordered_map<std::string, ApplicationFieldOwnership> fieldOwnership;
        bool canonicalSchedule = false;
        bool customUpdateScheduled = false;
        bool hasExplicitSchedule = false;
        bool lowered = false;

        void lower(DeclarationGroup& group, const std::vector<std::string>& ownedSystems,
                   const std::unordered_set<std::string>& applicationResources);
    };
} // namespace wio
