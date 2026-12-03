#pragma once

#include <algorithm>
#include <cassert>
#include <mutex>
#include <utility>
#include <vector>

namespace wio::vm::detail
{
    // Interpreter reentry can acquire the same gate several times (eager
    // coroutines and native callbacks). A blocking boundary must release the
    // entire current-thread claim, not just the innermost recursive lock.
    class ExecutionMutex final
    {
    public:
        void lock()
        {
            auto entry = std::ranges::find(held_, this, &Held::mutex);
            if (entry == held_.end())
                entry = held_.insert(held_.end(), {this, 0});
            try
            {
                mutex_.lock();
                ++entry->depth;
            }
            catch (...)
            {
                if (!entry->depth)
                    held_.erase(entry);
                throw;
            }
        }

        void unlock()
        {
            const auto entry = std::ranges::find(held_, this, &Held::mutex);
            assert(entry != held_.end() && entry->depth);
            if (!--entry->depth)
                held_.erase(entry);
            mutex_.unlock();
        }

        class Suspension final
        {
        public:
            explicit Suspension(ExecutionMutex& mutex, bool enabled = true) : mutex_(mutex)
            {
                const auto entry = std::ranges::find(held_, &mutex, &Held::mutex);
                depth_ = enabled && entry != held_.end() ? entry->depth : 0;
                for (unsigned depth = 0; depth < depth_; ++depth)
                    mutex_.unlock();
            }

            ~Suspension()
            {
                for (unsigned depth = 0; depth < depth_; ++depth)
                    mutex_.lock();
            }

            Suspension(const Suspension&) = delete;
            Suspension& operator=(const Suspension&) = delete;

        private:
            ExecutionMutex& mutex_;
            unsigned depth_ = 0;
        };

    private:
        struct Held
        {
            ExecutionMutex* mutex;
            unsigned depth;
        };

        static thread_local std::vector<Held> held_;
        std::recursive_mutex mutex_;
    };
}
