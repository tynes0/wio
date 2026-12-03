#pragma once

#include <cassert>
#include <mutex>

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
            mutex_.lock();
            ++depth_;
        }

        void unlock()
        {
            assert(depth_);
            --depth_;
            mutex_.unlock();
        }

        class Suspension final
        {
        public:
            explicit Suspension(ExecutionMutex& mutex, bool enabled = true) : mutex_(mutex)
            {
                // The caller owns the gate. Its recursion count is protected
                // by the underlying mutex, including across full suspension.
                depth_ = enabled ? mutex.depth_ : 0;
                assert(!enabled || depth_);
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
        std::recursive_mutex mutex_;
        unsigned depth_ = 0;
    };
}
