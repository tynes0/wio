#include <wir_module_globals.h>
#include <wio_module_globals.h>

#include <atomic>
#include <chrono>
#include <future>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace
{
    using wio::native_abi::ModuleGlobalLease;
    using wio::wir_backend::ModuleGlobalCell;
    using wio::wir_backend::ModuleGlobalLifetime;

    void require(bool condition, const char* message)
    {
        if (!condition)
            throw std::runtime_error(message);
    }

    template <class Action> void rejects(Action action, const char* message)
    {
        try
        {
            action();
        }
        catch (const std::runtime_error& error)
        {
            require(std::string{error.what()}.find(message) != std::string::npos, "unexpected failure message");
            return;
        }
        throw std::runtime_error("expected failure was not reported");
    }

    struct Resource
    {
        int id;
        std::vector<int>* released;

        ~Resource()
        {
            // Teardown is allowed to start/join a native thread too. This must
            // not execute at DLL detach or under a module lifetime mutex.
            std::thread worker{[&] { released->push_back(id); }};
            worker.join();
        }
    };

    static_assert(std::is_trivially_destructible_v<ModuleGlobalCell<Resource>>);
    constinit ModuleGlobalCell<Resource> staticStorage;

    void successfulLifecycle()
    {
        ModuleGlobalLifetime lifetime;
        ModuleGlobalCell<int> first;
        ModuleGlobalCell<Resource> second;
        std::vector<int> released;
        int initialized = 0;
        auto initialize = [&]
        {
            ++initialized;
            first.construct([] { return 30; });
            int callbackValue = 0;
            std::thread callback{[&] { callbackValue = first.get(); }};
            callback.join();
            require(callbackValue == 30, "callback could not read an earlier global");
            second.construct([&] { return Resource{7, &released}; });
        };
        auto cleanup = [&]
        {
            second.destroy();
            first.destroy();
        };
        rejects([&] { (void)first.get(); }, "uninitialized");
        lifetime.acquire(initialize, cleanup);
        lifetime.acquire(initialize, cleanup);
        require(initialized == 1, "second loader initialized globals again");
        lifetime.release(cleanup);
        require(first.get() == 30 && released.empty(), "first loader finalized shared globals");
        lifetime.release(cleanup);
        lifetime.release(cleanup);
        require(released == std::vector<int>{7}, "resource was not released exactly once");
        rejects([&] { (void)first.get(); }, "finalized");
        rejects([&] { lifetime.acquire(initialize, cleanup); }, "finalized");
    }

    void failedInitialization()
    {
        ModuleGlobalLifetime lifetime;
        ModuleGlobalCell<Resource> first;
        ModuleGlobalCell<Resource> second;
        ModuleGlobalCell<Resource> third;
        std::vector<int> released;
        auto cleanup = [&]
        {
            third.destroy();
            second.destroy();
            first.destroy();
            throw std::runtime_error("secondary cleanup error");
        };
        auto initialize = [&]
        {
            first.construct([&] { return Resource{1, &released}; });
            second.construct([&] { return Resource{2, &released}; });
            third.construct([]() -> Resource { throw std::runtime_error("primary initializer error"); });
        };
        rejects([&] { lifetime.acquire(initialize, cleanup); }, "primary initializer error");
        require(released == std::vector<int>({2, 1}), "rollback order or count is incorrect");
        rejects([&] { (void)third.get(); }, "uninitialized");
        rejects([&] { lifetime.acquire(initialize, cleanup); }, "primary initializer error");
        lifetime.release(cleanup);
        require(released.size() == 2, "failed initialization cleaned up twice");
    }

    void concurrentAcquisition()
    {
        using namespace std::chrono_literals;
        ModuleGlobalLifetime lifetime;
        ModuleGlobalCell<int> value;
        std::promise<void> entered;
        std::promise<void> proceed;
        auto ready = proceed.get_future().share();
        auto cleanup = [&] { value.destroy(); };
        auto first = std::async(std::launch::async,
                                [&]
                                {
                                    lifetime.acquire(
                                        [&]
                                        {
                                            entered.set_value();
                                            ready.wait();
                                            value.construct([] { return 42; });
                                        },
                                        cleanup);
                                });
        entered.get_future().get();
        std::atomic_bool enteredSecond = false;
        auto second =
            std::async(std::launch::async,
                       [&]
                       {
                           enteredSecond = true;
                           lifetime.acquire([] { throw std::runtime_error("duplicate initialization"); }, cleanup);
                           return value.get();
                       });
        while (!enteredSecond.load())
            std::this_thread::yield();
        const bool blocked = second.wait_for(10ms) == std::future_status::timeout;
        proceed.set_value();
        first.get();
        require(second.get() == 42 && blocked, "concurrent loader did not await publication");
        lifetime.release(cleanup);
        require(value.get() == 42, "concurrent second lease was lost");
        lifetime.release(cleanup);
    }

    void recursiveAcquisition()
    {
        ModuleGlobalLifetime lifetime;
        rejects([&] { lifetime.acquire([&] { lifetime.acquire([] {}, [] {}); }, [] {}); }, "recursive");
        lifetime.release([] {});
    }

    int acquired = 0;
    int released = 0;
    WioNativeAbiStatus acquire(WioNativeAbiFailure*) noexcept
    {
        ++acquired;
        return WIO_NATIVE_ABI_OK;
    }

    WioNativeAbiStatus release(WioNativeAbiFailure*) noexcept
    {
        ++released;
        return WIO_NATIVE_ABI_OK;
    }

    WioNativeAbiStatus failAcquire(WioNativeAbiFailure*) noexcept
    {
        return WIO_NATIVE_ABI_EXCEPTION;
    }

    void hostLeases()
    {
        WioModuleGlobalsApi api{WIO_MODULE_GLOBALS_API_VERSION, sizeof(WioModuleGlobalsApi), acquire, release};
        ModuleGlobalLease first;
        first.acquire(&api);
        rejects([&] { first.acquire(&api); }, "already acquired");
        ModuleGlobalLease second{std::move(first)};
        require(!first && second, "move did not transfer the lease");
        first = std::move(second);
        first.reset();
        first.reset();
        require(acquired == 1 && released == 1, "host lease was not released exactly once");
        rejects([&] { first.acquire(nullptr); }, "invalid");
        api.version = 0;
        rejects([&] { first.acquire(&api); }, "invalid");
        api.version = WIO_MODULE_GLOBALS_API_VERSION;
        api.size = 0;
        rejects([&] { first.acquire(&api); }, "invalid");
        api.size = sizeof(api);
        api.acquire = nullptr;
        rejects([&] { first.acquire(&api); }, "invalid");
        api.acquire = failAcquire;
        rejects([&] { first.acquire(&api); }, "initialization failed");
        require(!first && released == 2, "failed host acquisition did not release its retained failure");
    }
} // namespace

int main()
{
    try
    {
        successfulLifecycle();
        failedInitialization();
        concurrentAcquisition();
        recursiveAcquisition();
        hostLeases();
        std::cout << "module globals: leases, callbacks, rollback, teardown and sidecar validation passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
