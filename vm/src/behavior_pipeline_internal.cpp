#include "behavior_pipeline_internal.h"
#include "place_storage_internal.h"

#include <algorithm>
#include <memory>
#include <utility>

namespace wio::vm::detail
{
    namespace
    {
        // Pinned bytecode phase codes, not source-language keyword ordinals.
        constexpr std::uint8_t Pre = 2;
        constexpr std::uint8_t Post = 3;
        constexpr std::uint8_t Finally = 4;
        constexpr std::uint8_t Around = 5;
        constexpr std::uint8_t Reference = 29;
        constexpr std::uint8_t Any = 19;

        void appendFailure(ExecutionError& primary, const ExecutionError& secondary)
        {
            primary.cleanupFailures.push_back({secondary.code, secondary.message, secondary.stack});
            primary.cleanupFailures.insert(primary.cleanupFailures.end(), secondary.cleanupFailures.begin(),
                                           secondary.cleanupFailures.end());
        }
    } // namespace

    std::vector<BehaviorPipeline> collectBehaviorPipelines(const bytecode::Module& module)
    {
        std::vector<std::vector<const bytecode::AttributeApplication*>> applications(module.functions.size());
        for (const auto& application : module.contract.attributes)
            if (application.targetFunction < applications.size())
                applications[application.targetFunction].push_back(&application);
        std::vector<BehaviorPipeline> result(module.functions.size());
        for (std::size_t function = 0; function < applications.size(); ++function)
        {
            auto& ordered = applications[function];
            std::ranges::stable_sort(ordered, {}, &bytecode::AttributeApplication::sourceOrder);
            for (const auto* application : ordered)
                for (const auto& processor : application->processors)
                    if (processor.phase == Pre || processor.phase == Post || processor.phase == Finally ||
                        processor.phase == Around)
                        result[function].push_back(&processor);
        }
        return result;
    }

    BehaviorInvocation::BehaviorInvocation(const bytecode::Module& module, const BehaviorPipeline& pipeline,
                                           Value receiver)
        : module_(module), receiver_(std::move(receiver))
    {
        processors_.reserve(pipeline.size());
        for (const auto* descriptor : pipeline)
            processors_.push_back({descriptor, {}});
    }

    bool BehaviorInvocation::hasAround() const noexcept
    {
        return std::ranges::any_of(processors_,
                                   [](const Processor& processor) { return processor.descriptor->phase == Around; });
    }

    bool BehaviorInvocation::skipped() const noexcept
    {
        return skipped_;
    }

    ExecutionResult BehaviorInvocation::initialize(BehaviorServices& services)
    {
        for (auto& processor : processors_)
        {
            auto created = services.construct(processor.descriptor->processorType);
            if (!created.succeeded())
                return created;
            processor.instance = created.value();
        }
        return ExecutionResult::success();
    }

    ExecutionResult BehaviorInvocation::hook(BehaviorServices& services, Processor& processor, const Value* argument,
                                             const bool unwinding)
    {
        const auto& descriptor = *processor.descriptor;
        if (descriptor.hookFunction >= module_.functions.size())
            return ExecutionResult::failure({"WVM1250", "Attribute processor hook is outside the module"});
        const auto& function = module_.functions[descriptor.hookFunction];
        std::vector<Value> arguments;
        // Processor instances are owned here; hooks borrow their receiver.
        arguments.push_back(services.borrowObject(processor.instance));
        PlaceStorage argumentPlace;
        if (argument)
        {
            if (function.parameters.size() != 2)
                return ExecutionResult::failure({"WVM1250", "Attribute processor hook argument count is invalid"});
            const auto type = function.parameters[1].type;
            if (type >= module_.types.size())
                return ExecutionResult::failure({"WVM1250", "Attribute processor hook argument type is invalid"});
            if (module_.types[type].kind == Reference)
            {
                if (argument->kind() == Value::Kind::Object || argument->kind() == Value::Kind::ObjectBorrow)
                    arguments.push_back(services.borrowObject(*argument));
                else if (argument->kind() == Value::Kind::Place)
                    arguments.push_back(*argument);
                else
                {
                    argumentPlace.alias = const_cast<Value*>(argument);
                    argumentPlace.initialized = true;
                    arguments.push_back(Value::place(&argumentPlace));
                }
            }
            else if (module_.types[type].kind == Any && module_.string(descriptor.hookMode).starts_with("receiver_any"))
            {
                const Value* payload = argument;
                if (argument->kind() == Value::Kind::Place && argument->asPlace() && argument->asPlace()->initialized)
                    payload = &argument->asPlace()->storedValue();
                arguments.push_back(Value::any(payload->aggregateType(), payload->retainObject()));
            }
            else
                arguments.push_back(argument->cloneOwned());
        }
        return unwinding ? services.invokeCleanup(descriptor.hookFunction, arguments)
                         : services.invoke(descriptor.hookFunction, arguments);
    }

    ExecutionResult BehaviorInvocation::enter(BehaviorServices& services)
    {
        entered_ = true;
        for (auto& processor : processors_)
        {
            const auto& descriptor = *processor.descriptor;
            if (descriptor.phase != Pre)
                continue;
            const auto mode = module_.string(descriptor.hookMode);
            auto result = hook(services, processor, mode.starts_with("receiver_") ? &receiver_ : nullptr);
            if (!result.succeeded())
                return result;
            if (mode.ends_with("_guard") && result.value().kind() != Value::Kind::Boolean)
                return ExecutionResult::failure({"WVM1250", "Attribute precondition must return a boolean"});
            if (mode.ends_with("_guard") && !result.value().asBoolean())
            {
                // Match the current native contract: a guard returns directly,
                // without entering the body/post/finally completion pipeline.
                skipped_ = true;
                finished_ = true;
                break;
            }
        }
        return ExecutionResult::success();
    }

    ExecutionResult BehaviorInvocation::finalize(BehaviorServices& services, bool succeeded)
    {
        for (auto processor = processors_.rbegin(); processor != processors_.rend(); ++processor)
        {
            if (processor->descriptor->phase != Finally || processor->finalized)
                continue;
            processor->finalized = true;
            const Value outcome = Value::boolean(succeeded);
            auto result = hook(services, *processor,
                               module_.string(processor->descriptor->hookMode) == "outcome_bool" ? &outcome : nullptr,
                               !succeeded);
            if (!result.succeeded())
                return result;
        }
        return ExecutionResult::success();
    }

    ExecutionResult BehaviorInvocation::finish(BehaviorServices& services, const Value& result)
    {
        if (finished_ || aroundComplete_)
            return ExecutionResult::success();
        for (auto processor = processors_.rbegin(); processor != processors_.rend(); ++processor)
        {
            if (processor->descriptor->phase != Post)
                continue;
            auto observed = hook(services, *processor,
                                 module_.string(processor->descriptor->hookMode) == "result" ? &result : nullptr);
            if (!observed.succeeded())
                return observed;
        }
        auto finalized = finalize(services, true);
        if (finalized.succeeded())
            finished_ = true;
        return finalized;
    }

    ExecutionResult BehaviorInvocation::aroundAt(BehaviorServices& services, std::size_t index,
                                                 const std::function<ExecutionResult()>& body)
    {
        while (index < processors_.size() && processors_[index].descriptor->phase != Around)
            ++index;
        if (index == processors_.size())
        {
            auto entered = enter(services);
            if (!entered.succeeded())
            {
                auto error = entered.error();
                unwind(services, error);
                return ExecutionResult::failure(std::move(error));
            }
            if (skipped_)
                return ExecutionResult::success();
            auto result = body();
            if (!result.succeeded())
            {
                auto error = result.error();
                unwind(services, error);
                return ExecutionResult::failure(std::move(error));
            }
            auto completed = finish(services, result.value());
            if (completed.succeeded())
                return result;
            auto error = completed.error();
            unwind(services, error);
            return ExecutionResult::failure(std::move(error));
        }
        auto used = std::make_shared<bool>(false);
        Value proceed = services.makeProceed(
            [&, index, used]
            {
                if (std::exchange(*used, true))
                    return ExecutionResult::failure({"WVM1251", "Attribute Proceed may be invoked at most once"});
                return aroundAt(services, index + 1, body);
            });
        if (proceed.kind() != Value::Kind::Callable)
            return ExecutionResult::failure({"WVM1251", "Attribute Proceed has no available invocation slot"});
        auto result = hook(services, processors_[index], &proceed);
        services.retireProceed(proceed);
        return result;
    }

    ExecutionResult BehaviorInvocation::around(BehaviorServices& services, std::function<ExecutionResult()> body)
    {
        auto result = aroundAt(services, 0, body);
        if (!result.succeeded())
        {
            auto error = result.error();
            unwind(services, error);
            aroundComplete_ = true;
            return ExecutionResult::failure(std::move(error));
        }
        aroundComplete_ = true;
        return result;
    }

    void BehaviorInvocation::unwind(BehaviorServices& services, ExecutionError& error)
    {
        if (!entered_ || finished_ || aroundComplete_)
            return;
        // A throwing finally is already marked. Continue the remaining exit
        // hooks exactly once, retaining the original failure for diagnostics.
        for (;;)
        {
            auto finalized = finalize(services, false);
            if (finalized.succeeded())
                break;
            appendFailure(error, finalized.error());
        }
        finished_ = true;
    }

    void BehaviorInvocation::cleanup(BehaviorServices& services, ExecutionError& error)
    {
        for (auto processor = processors_.rbegin(); processor != processors_.rend(); ++processor)
            services.cleanup(processor->instance, error);
        receiver_ = {};
    }
} // namespace wio::vm::detail
