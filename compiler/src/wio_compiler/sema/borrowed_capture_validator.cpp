#include "wio/sema/borrowed_capture_validator.h"

#include "wio/ast/ast.h"
#include "wio/common/logger.h"
#include "wio/sema/symbol.h"
#include "wio/sema/type_queries.h"

#include <algorithm>
#include <ranges>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace wio::sema
{
    namespace
    {
        using Borrows = std::vector<const Symbol*>;
        using Values = std::unordered_map<const Symbol*, Borrows>;

        void merge(Borrows& destination, const Borrows& source)
        {
            for (const auto* owner : source)
            {
                if (std::ranges::find(destination, owner) == destination.end())
                    destination.push_back(owner);
            }
        }

        void merge(Values& destination, const Values& source)
        {
            for (const auto& [symbol, borrows] : source)
                merge(destination[symbol], borrows);
        }

        bool canCarryBorrow(const Ref<Type>& type)
        {
            const auto resolved = type_queries::unwrapAliasType(type);
            if (!resolved)
                return false;
            switch (resolved->kind())
            {
            case TypeKind::Reference:
            case TypeKind::Function:
            case TypeKind::Struct:
            case TypeKind::Array:
            case TypeKind::Dictionary:
            case TypeKind::Nullable:
            case TypeKind::GenericParameter:
                return true;
            default:
                return false;
            }
        }

        class BorrowedCaptureValidator final
        {
            struct Owner
            {
                const ASTNode* activation;
                std::vector<const ASTNode*> scopes;
            };

            Values values_;
            Values references_;
            std::unordered_map<const Symbol*, Owner> owners_;
            const ASTNode* activation_ = nullptr;
            std::vector<const ASTNode*> scopes_;
            std::unordered_set<const ASTNode*> diagnosed_;

            const Symbol* root(const Expression* value) const
            {
                if (!value)
                    return nullptr;
                if (const auto* member = value->as<MemberAccessExpression>())
                    return root(member->object.Get());
                if (const auto* index = value->as<ArrayAccessExpression>())
                    return root(index->object.Get());
                return value->referencedSymbol.Lock().Get();
            }

            Borrows borrowOwners(const Expression* value) const
            {
                if (!value)
                    return {};
                if (const auto* reference = value->as<RefExpression>())
                {
                    const auto* owner = root(reference->operand.Get());
                    if (!owner || owner->flags.get_isGlobal())
                        return {};
                    const auto type = type_queries::unwrapAliasType(owner->type);
                    if (!type || type->kind() != TypeKind::Reference)
                        return {owner};
                    const auto found = references_.find(owner);
                    return found != references_.end() ? found->second : Borrows{};
                }
                if (const auto* conditional = value->as<ConditionalExpression>())
                {
                    auto result = borrowOwners(conditional->whenTrue.Get());
                    merge(result, borrowOwners(conditional->whenFalse.Get()));
                    return result;
                }
                if (const auto* call = value->as<FunctionCallExpression>())
                {
                    if (call->borrowOrigin == BorrowOrigin::Static)
                        return {};
                    Borrows result;
                    for (const auto& argument : call->arguments)
                        merge(result, borrowOwners(argument.Get()));
                    return result;
                }
                if (const auto* owner = root(value))
                {
                    const auto found = references_.find(owner);
                    if (found != references_.end())
                        return found->second;
                }
                return {};
            }

            void define(const Identifier* name)
            {
                const auto symbol = name ? name->referencedSymbol.Lock() : nullptr;
                if (activation_ && symbol && !symbol->flags.get_isGlobal())
                    owners_.insert_or_assign(symbol.Get(), Owner{activation_, scopes_});
            }

            void reject(const ASTNode& node, const Symbol& owner, const char* operation)
            {
                if (!diagnosed_.insert(&node).second)
                    return;
                WIO_LOG_ADD_ERROR(
                    node.location(),
                    "Cannot {} a callable borrowing local '{}'; the captured ref/view would outlive its "
                    "owner. Capture an owning value instead, or invoke the callable inside the owner's scope.",
                    operation, owner.name);
            }

            void checkReturn(const ASTNode& node, const Borrows& borrows)
            {
                for (const auto* owner : borrows)
                {
                    const auto found = owners_.find(owner);
                    if (found != owners_.end() && found->second.activation == activation_)
                        reject(node, *owner, "return");
                }
            }

            void store(const Expression& target, const Borrows& borrows, bool replace)
            {
                const auto* destination = root(&target);
                if (!destination)
                    return;
                const auto destinationOwner = owners_.find(destination);
                for (const auto* owner : borrows)
                {
                    const auto found = owners_.find(owner);
                    if (found == owners_.end())
                        continue;
                    // A same/inner-scope local can hold a borrowed callable. A
                    // global, caller cell or outer lexical scope cannot acquire
                    // a borrow rooted in a shorter-lived local activation.
                    if (destinationOwner == owners_.end() ||
                        destinationOwner->second.activation != found->second.activation ||
                        !std::ranges::equal(destinationOwner->second.scopes |
                                                std::views::take(found->second.scopes.size()),
                                            found->second.scopes))
                        reject(target, *owner, "store");
                }
                if (replace && target.is<Identifier>())
                    values_[destination] = borrows;
                else
                    merge(values_[destination], borrows);
            }

            Borrows callable(const ASTNode& node, const std::vector<Parameter>& parameters, const Statement* body,
                             const LambdaExpression* lambda = nullptr)
            {
                if (!body)
                    return {};
                Borrows captures;
                if (lambda)
                {
                    for (const auto& weak : lambda->capturedSymbols)
                    {
                        if (const auto symbol = weak.Lock())
                        {
                            merge(captures, values_[symbol.Get()]);
                            const auto type = type_queries::unwrapAliasType(symbol->type);
                            if (type && type->kind() == TypeKind::Reference)
                                merge(captures, references_[symbol.Get()]);
                        }
                    }
                }
                auto savedValues = values_;
                auto savedReferences = references_;
                auto savedOwners = owners_;
                const auto* savedActivation = activation_;
                auto savedScopes = scopes_;
                activation_ = &node;
                scopes_ = {&node};
                if (lambda)
                {
                    // Value captures have their own copied storage. References
                    // still name their original owner, not that capture slot.
                    for (const auto& weak : lambda->capturedSymbols)
                    {
                        if (const auto symbol = weak.Lock())
                        {
                            const auto type = type_queries::unwrapAliasType(symbol->type);
                            if (type && type->kind() != TypeKind::Reference)
                                owners_.insert_or_assign(symbol.Get(), Owner{activation_, scopes_});
                        }
                    }
                }
                for (const auto& parameter : parameters)
                    define(parameter.name.Get());
                if (lambda && body && body->is<ExpressionStatement>())
                    checkReturn(*body, expression(body->as<ExpressionStatement>()->expression.Get()));
                else
                    statement(body);
                values_ = std::move(savedValues);
                references_ = std::move(savedReferences);
                owners_ = std::move(savedOwners);
                activation_ = savedActivation;
                scopes_ = std::move(savedScopes);
                return captures;
            }

            Borrows expression(const Expression* value)
            {
                if (!value)
                    return {};
                Borrows result;
                if (const auto* identifier = value->as<Identifier>())
                {
                    if (const auto* symbol = root(identifier))
                        result = values_[symbol];
                }
                else if (const auto* reference = value->as<RefExpression>())
                {
                    expression(reference->operand.Get());
                }
                else if (const auto* lambda = value->as<LambdaExpression>())
                    result = callable(*lambda, lambda->parameters, lambda->body.Get(), lambda);
                else if (const auto* assignment = value->as<AssignmentExpression>())
                {
                    expression(assignment->left.Get());
                    result = expression(assignment->right.Get());
                    store(*assignment->left, result, assignment->op.type == TokenType::opAssign);
                    const auto rightType = type_queries::unwrapAliasType(assignment->right->refType.Lock());
                    if (rightType && rightType->kind() == TypeKind::Reference)
                    {
                        if (const auto* destination = root(assignment->left.Get()))
                            merge(references_[destination], borrowOwners(assignment->right.Get()));
                    }
                }
                else if (const auto* binary = value->as<BinaryExpression>())
                {
                    result = expression(binary->left.Get());
                    merge(result, expression(binary->right.Get()));
                }
                else if (const auto* unary = value->as<UnaryExpression>())
                {
                    result = expression(unary->operand.Get());
                    if (unary->op.type == TokenType::kwDeref)
                    {
                        for (const auto* owner : borrowOwners(unary->operand.Get()))
                            merge(result, values_[owner]);
                    }
                }
                else if (const auto* fit = value->as<FitExpression>())
                    result = expression(fit->operand.Get());
                else if (const auto* expansion = value->as<PackExpansionExpression>())
                    result = expression(expansion->operand.Get());
                else if (const auto* conditional = value->as<ConditionalExpression>())
                {
                    expression(conditional->condition.Get());
                    const auto incoming = values_;
                    const auto incomingReferences = references_;
                    result = expression(conditional->whenTrue.Get());
                    const auto afterTrue = values_;
                    const auto afterTrueReferences = references_;
                    values_ = incoming;
                    references_ = incomingReferences;
                    merge(result, expression(conditional->whenFalse.Get()));
                    merge(values_, afterTrue);
                    merge(references_, afterTrueReferences);
                }
                else if (const auto* call = value->as<FunctionCallExpression>())
                {
                    expression(call->callee.Get());
                    for (const auto& argument : call->arguments)
                        merge(result, expression(argument.Get()));
                    // Only constructors and direct callable-return forwarding
                    // carry argument provenance here. An arbitrary Result or
                    // component return does not imply that it retains inputs.
                    auto type = type_queries::unwrapAliasType(value->refType.Lock());
                    if (type && type->kind() == TypeKind::Nullable)
                        type = type_queries::unwrapAliasType(type.AsFast<NullableType>()->valueType);
                    if (!call->resolvedConstructorType.Lock() && (!type || type->kind() != TypeKind::Function))
                        result.clear();
                    else if (type && type->kind() == TypeKind::Function)
                    {
                        for (const auto& argument : call->arguments)
                            merge(result, borrowOwners(argument.Get()));
                    }
                }
                else if (const auto* member = value->as<MemberAccessExpression>())
                    result = expression(member->object.Get());
                else if (const auto* index = value->as<ArrayAccessExpression>())
                {
                    result = expression(index->object.Get());
                    expression(index->index.Get());
                }
                else if (const auto* array = value->as<ArrayLiteral>())
                {
                    for (const auto& element : array->elements)
                        merge(result, expression(element.Get()));
                }
                else if (const auto* dictionary = value->as<DictionaryLiteral>())
                {
                    for (const auto& [key, entry] : dictionary->pairs)
                    {
                        merge(result, expression(key.Get()));
                        merge(result, expression(entry.Get()));
                    }
                }
                else if (const auto* text = value->as<InterpolatedStringLiteral>())
                {
                    for (const auto& part : text->parts)
                        expression(part.Get());
                }
                else if (const auto* match = value->as<MatchExpression>())
                {
                    expression(match->value.Get());
                    const auto incoming = values_;
                    const auto incomingReferences = references_;
                    auto joined = incoming;
                    auto joinedReferences = incomingReferences;
                    for (const auto& branch : match->cases)
                    {
                        values_ = incoming;
                        references_ = incomingReferences;
                        expression(branch.guard.Get());
                        if (const auto* body = branch.body ? branch.body->as<ExpressionStatement>() : nullptr)
                            merge(result, expression(body->expression.Get()));
                        else
                            statement(branch.body.Get());
                        merge(joined, values_);
                        merge(joinedReferences, references_);
                    }
                    values_ = std::move(joined);
                    references_ = std::move(joinedReferences);
                }
                return canCarryBorrow(value->refType.Lock()) ? result : Borrows{};
            }

            void statement(const Statement* node)
            {
                if (!node)
                    return;
                if (const auto* block = node->as<BlockStatement>())
                {
                    scopes_.push_back(block);
                    for (const auto& child : block->statements)
                        statement(child.Get());
                    scopes_.pop_back();
                }
                else if (const auto* variable = node->as<VariableDeclaration>())
                {
                    define(variable->name.Get());
                    const auto symbol = variable->name->referencedSymbol.Lock();
                    const auto initial = expression(variable->initializer.Get());
                    if (symbol && canCarryBorrow(symbol->type))
                    {
                        values_[symbol.Get()] = initial;
                        const auto type = type_queries::unwrapAliasType(symbol->type);
                        if (type && type->kind() == TypeKind::Reference)
                            references_[symbol.Get()] = borrowOwners(variable->initializer.Get());
                    }
                }
                else if (const auto* body = node->as<ExpressionStatement>())
                    expression(body->expression.Get());
                else if (const auto* returned = node->as<ReturnStatement>())
                {
                    const auto result = expression(returned->value.Get());
                    const auto type =
                        returned->value ? type_queries::unwrapAliasType(returned->value->refType.Lock()) : nullptr;
                    if (type && type->kind() != TypeKind::Reference)
                        checkReturn(*returned, result);
                }
                else if (const auto* branch = node->as<IfStatement>())
                {
                    expression(branch->condition.Get());
                    const auto incoming = values_;
                    const auto incomingReferences = references_;
                    statement(branch->thenBranch.Get());
                    const auto afterTrue = values_;
                    const auto afterTrueReferences = references_;
                    values_ = incoming;
                    references_ = incomingReferences;
                    statement(branch->elseBranch.Get());
                    merge(values_, afterTrue);
                    merge(references_, afterTrueReferences);
                }
                else if (const auto* loop = node->as<WhileStatement>())
                {
                    expression(loop->condition.Get());
                    const auto incoming = values_;
                    statement(loop->body.Get());
                    merge(values_, incoming);
                }
                else if (const auto* loop = node->as<ForInStatement>())
                {
                    expression(loop->iterable.Get());
                    expression(loop->step.Get());
                    const auto incoming = values_;
                    for (const auto& binding : loop->bindings)
                        define(binding.Get());
                    statement(loop->body.Get());
                    merge(values_, incoming);
                }
                else if (const auto* loop = node->as<CForStatement>())
                {
                    statement(loop->initializer.Get());
                    expression(loop->condition.Get());
                    const auto incoming = values_;
                    statement(loop->body.Get());
                    expression(loop->increment.Get());
                    merge(values_, incoming);
                }
                else if (const auto* function = node->as<FunctionDeclaration>())
                    callable(*function, function->parameters, function->body.Get());
                else if (const auto* object = node->as<ObjectDeclaration>())
                {
                    for (const auto& member : object->members)
                        statement(member.declaration.Get());
                }
                else if (const auto* component = node->as<ComponentDeclaration>())
                {
                    for (const auto& member : component->members)
                        statement(member.declaration.Get());
                }
                else if (const auto* extension = node->as<ExtensionDeclaration>())
                {
                    for (const auto& member : extension->members)
                        statement(member.method.Get());
                }
                else if (const auto* realm = node->as<RealmDeclaration>())
                {
                    for (const auto& child : realm->statements)
                        statement(child.Get());
                }
                else if (const auto* group = node->as<DeclarationGroup>())
                {
                    for (const auto& child : group->declarations)
                        statement(child.Get());
                }
                else if (const auto* attributes = node->as<UsingAttributeStatement>())
                    statement(attributes->body.Get());
            }

        public:
            void validate(Program& program)
            {
                for (const auto& child : program.statements)
                    statement(child.Get());
            }
        };
    } // namespace

    void validateBorrowedCaptureEscapes(Program& program)
    {
        BorrowedCaptureValidator{}.validate(program);
    }
} // namespace wio::sema
