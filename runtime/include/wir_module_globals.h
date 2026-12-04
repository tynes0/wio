#pragma once

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <memory>
#include <mutex>
#include <new>
#include <stdexcept>
#include <thread>
#include <utility>

namespace wio::wir_backend
{
    // Trivial static storage: neither construction nor DLL detach executes T.
    template <class T> class ModuleGlobalCell final
    {
    public:
        constexpr ModuleGlobalCell() noexcept = default;

        template <class Factory> void construct(Factory&& factory)
        {
            if (initialized_.load(std::memory_order_acquire))
                throw std::runtime_error("Wio module global was initialized twice");
            ::new (static_cast<void*>(storage_)) T(std::forward<Factory>(factory)());
            initialized_.store(true, std::memory_order_release);
        }

        T& get()
        {
            if (!initialized_.load(std::memory_order_acquire))
                throw std::runtime_error("read from uninitialized or finalized Wio module global");
            return *std::launder(reinterpret_cast<T*>(storage_));
        }

        void destroy()
        {
            if (initialized_.exchange(false, std::memory_order_acq_rel))
                std::destroy_at(std::launder(reinterpret_cast<T*>(storage_)));
        }

    private:
        alignas(T) std::byte storage_[sizeof(T)]{};
        std::atomic_bool initialized_{false};
    };

    // One lease per host loader handle, not per Wio function invocation.
    // Callbacks may read completed cells during initialization without taking
    // this gate; ordinary concurrent loader acquisitions wait for publication.
    class ModuleGlobalLifetime final
    {
    public:
        template <class Initialize, class Cleanup> void acquire(Initialize initialize, Cleanup cleanup)
        {
            std::unique_lock lock{mutex_};
            while (phase_ == Phase::Initializing)
            {
                if (owner_ == std::this_thread::get_id())
                    throw std::runtime_error("recursive Wio module global initialization");
                changed_.wait(lock);
            }
            if (phase_ == Phase::Ready)
            {
                ++leases_;
                return;
            }
            if (phase_ == Phase::Failed)
                std::rethrow_exception(failure_);
            if (phase_ != Phase::Cold)
                throw std::runtime_error("Wio module globals have already been finalized");
            phase_ = Phase::Initializing;
            owner_ = std::this_thread::get_id();
            lock.unlock();
            try
            {
                initialize();
            }
            catch (...)
            {
                auto primary = std::current_exception();
                try
                {
                    cleanup();
                }
                catch (...)
                {
                }
                lock.lock();
                failure_ = primary;
                phase_ = Phase::Failed;
                owner_ = {};
                lock.unlock();
                changed_.notify_all();
                std::rethrow_exception(primary);
            }
            lock.lock();
            phase_ = Phase::Ready;
            leases_ = 1;
            owner_ = {};
            lock.unlock();
            changed_.notify_all();
        }

        template <class Cleanup> void release(Cleanup cleanup)
        {
            std::unique_lock lock{mutex_};
            if (phase_ == Phase::Failed)
            {
                auto failure = std::move(failure_);
                phase_ = Phase::Finalized;
                lock.unlock();
                // Destroy foreign exception payloads before unloading code.
                failure = {};
                return;
            }
            if (phase_ != Phase::Ready || leases_ == 0 || --leases_ != 0)
                return;
            phase_ = Phase::Finalizing;
            lock.unlock();
            std::exception_ptr error;
            try
            {
                cleanup();
            }
            catch (...)
            {
                error = std::current_exception();
            }
            lock.lock();
            phase_ = Phase::Finalized;
            lock.unlock();
            changed_.notify_all();
            if (error)
                std::rethrow_exception(error);
        }

    private:
        enum class Phase
        {
            Cold,
            Initializing,
            Ready,
            Failed,
            Finalizing,
            Finalized
        };
        std::mutex mutex_;
        std::condition_variable changed_;
        Phase phase_ = Phase::Cold;
        std::thread::id owner_;
        std::size_t leases_ = 0;
        std::exception_ptr failure_;
    };
} // namespace wio::wir_backend
