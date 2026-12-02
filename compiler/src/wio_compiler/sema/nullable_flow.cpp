#include "wio/sema/nullable_flow.h"
#include "wio/sema/type_queries.h"

namespace wio::sema::nullable_flow
{
    namespace
    {
        bool isAnd(TokenType op)
        {
            return op == TokenType::kwAnd || op == TokenType::opLogicalAnd;
        }

        bool isOr(TokenType op)
        {
            return op == TokenType::kwOr || op == TokenType::opLogicalOr;
        }
    } // namespace

    void invalidateCall(Symbols& symbols)
    {
        // An arbitrary call may rebind captured locals, globals or ref arguments.
        std::erase_if(symbols, [](const Symbol* symbol)
                      { return symbol->flags.get_isMutable() || symbol->flags.get_isGlobal(); });
    }

    Symbols intersect(const Symbols& left, const Symbols& right)
    {
        Symbols result;
        for (const Symbol* symbol : left)
        {
            if (right.contains(symbol))
                result.insert(symbol);
        }
        return result;
    }

    Symbols afterExpression(const NodePtr<Expression>& expression, Symbols incoming)
    {
        if (!expression)
            return incoming;
        if (const auto* binary = expression->as<BinaryExpression>())
        {
            if (binary->operatorDispatchKind == OperatorDispatchKind::None &&
                (isAnd(binary->op.type) || isOr(binary->op.type)))
            {
                const auto outcomes = condition(expression, incoming);
                return intersect(outcomes.whenTrue, outcomes.whenFalse);
            }
            return afterExpression(binary->right, afterExpression(binary->left, std::move(incoming)));
        }
        if (const auto* assignment = expression->as<AssignmentExpression>())
        {
            incoming = afterExpression(assignment->right, afterExpression(assignment->left, std::move(incoming)));
            if (assignment->left->is<Identifier>())
            {
                if (const auto symbol = assignment->left->referencedSymbol.Lock())
                    incoming.erase(symbol.Get());
            }
            else
            {
                invalidateCall(incoming);
            }
            return incoming;
        }
        if (const auto* call = expression->as<FunctionCallExpression>())
        {
            incoming = afterExpression(call->callee, std::move(incoming));
            for (const auto& argument : call->arguments)
                incoming = afterExpression(argument, std::move(incoming));
            invalidateCall(incoming);
            return incoming;
        }
        if (const auto* conditional = expression->as<ConditionalExpression>())
        {
            const auto outcomes = condition(conditional->condition, incoming);
            return intersect(afterExpression(conditional->whenTrue, outcomes.whenTrue),
                             afterExpression(conditional->whenFalse, outcomes.whenFalse));
        }
        if (const auto* unary = expression->as<UnaryExpression>())
            return afterExpression(unary->operand, std::move(incoming));
        if (const auto* borrow = expression->as<RefExpression>())
            return afterExpression(borrow->operand, std::move(incoming));
        if (const auto* fit = expression->as<FitExpression>())
            return afterExpression(fit->operand, std::move(incoming));
        if (const auto* member = expression->as<MemberAccessExpression>())
            return afterExpression(member->object, std::move(incoming));
        if (const auto* element = expression->as<ArrayAccessExpression>())
            return afterExpression(element->index, afterExpression(element->object, std::move(incoming)));
        if (const auto* array = expression->as<ArrayLiteral>())
        {
            for (const auto& element : array->elements)
                incoming = afterExpression(element, std::move(incoming));
            return incoming;
        }
        if (const auto* dictionary = expression->as<DictionaryLiteral>())
        {
            for (const auto& [key, value] : dictionary->pairs)
                incoming = afterExpression(value, afterExpression(key, std::move(incoming)));
            return incoming;
        }
        if (const auto* interpolation = expression->as<InterpolatedStringLiteral>())
        {
            for (const auto& part : interpolation->parts)
                incoming = afterExpression(part, std::move(incoming));
            return incoming;
        }
        if (const auto* range = expression->as<RangeExpression>())
            return afterExpression(range->end, afterExpression(range->start, std::move(incoming)));
        if (const auto* expansion = expression->as<PackExpansionExpression>())
            return afterExpression(expansion->operand, std::move(incoming));
        if (expression->is<Identifier>() || expression->is<NullExpression>() || expression->is<BoolLiteral>() ||
            expression->is<IntegerLiteral>() || expression->is<FloatLiteral>() || expression->is<StringLiteral>() ||
            expression->is<CharLiteral>() || expression->is<ByteLiteral>() || expression->is<DurationLiteral>() ||
            expression->is<TypeExpression>() || expression->is<SelfExpression>() || expression->is<SuperExpression>() ||
            expression->is<LambdaExpression>())
            return incoming;
        // Unknown expression forms do not establish new facts about mutable cells.
        invalidateCall(incoming);
        return incoming;
    }

    Outcomes condition(const NodePtr<Expression>& expression, const Symbols& incoming)
    {
        if (const auto* unary = expression ? expression->as<UnaryExpression>() : nullptr;
            unary && (unary->op.type == TokenType::kwNot || unary->op.type == TokenType::opLogicalNot))
        {
            auto outcomes = condition(unary->operand, incoming);
            return {std::move(outcomes.whenFalse), std::move(outcomes.whenTrue)};
        }
        const auto* binary = expression ? expression->as<BinaryExpression>() : nullptr;
        if (binary && binary->operatorDispatchKind == OperatorDispatchKind::None)
        {
            if (isAnd(binary->op.type))
            {
                auto left = condition(binary->left, incoming);
                auto right = condition(binary->right, left.whenTrue);
                return {std::move(right.whenTrue), intersect(left.whenFalse, right.whenFalse)};
            }
            if (isOr(binary->op.type))
            {
                auto left = condition(binary->left, incoming);
                auto right = condition(binary->right, left.whenFalse);
                return {intersect(left.whenTrue, right.whenTrue), std::move(right.whenFalse)};
            }
        }
        Symbols after = afterExpression(expression, incoming);
        Outcomes outcomes{after, std::move(after)};
        if (!binary || (binary->op.type != TokenType::opEqual && binary->op.type != TokenType::opNotEqual))
            return outcomes;
        const bool leftNull = binary->left->is<NullExpression>();
        const bool rightNull = binary->right->is<NullExpression>();
        if (leftNull == rightNull)
            return outcomes;
        const auto& candidate = leftNull ? binary->right : binary->left;
        const auto symbol = candidate->is<Identifier>() ? candidate->referencedSymbol.Lock() : nullptr;
        const auto type = symbol ? type_queries::unwrapAliasType(symbol->type) : nullptr;
        if (!type || type->kind() != TypeKind::Nullable)
            return outcomes;
        auto& nonNull = binary->op.type == TokenType::opNotEqual ? outcomes.whenTrue : outcomes.whenFalse;
        auto& null = binary->op.type == TokenType::opNotEqual ? outcomes.whenFalse : outcomes.whenTrue;
        nonNull.insert(symbol.Get());
        null.erase(symbol.Get());
        return outcomes;
    }
} // namespace wio::sema::nullable_flow
