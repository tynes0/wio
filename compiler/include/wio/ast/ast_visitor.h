#pragma once

namespace wio
{
    struct ASTNode;
#define X(name) struct name;
#include "ast_nodes.def"
#undef X

    // NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
    struct ASTVisitor
    {
        virtual ~ASTVisitor() = default;
        // Optional semantic observation after the concrete visitor resolves a
        // node. Other visitors pay no policy/state coupling.
        virtual void afterVisit(ASTNode&) {}

        // NOLINTNEXTLINE(bugprone-macro-parentheses)
#       define X(item) virtual void visit(item& node) = 0;
#       include "ast_nodes.def"
#       undef X
    };
}
