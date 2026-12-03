#include "execution_mutex_internal.h"

namespace wio::vm::detail
{
    thread_local std::vector<ExecutionMutex::Held> ExecutionMutex::held_;
}
