#pragma once

#include "wio/ast/ast.h"
#include "wio/sema/symbol.h"
#include <unordered_set>

namespace wio::sema::nullable_flow
{
    using Symbols = std::unordered_set<const Symbol*>;

    struct Outcomes
    {
        Symbols whenTrue;
        Symbols whenFalse;
    };

    Symbols intersect(const Symbols& left, const Symbols& right);
    void invalidateCall(Symbols& symbols);
    Outcomes condition(const NodePtr<Expression>& expression, const Symbols& incoming);
    Symbols afterExpression(const NodePtr<Expression>& expression, Symbols incoming);
} // namespace wio::sema::nullable_flow
