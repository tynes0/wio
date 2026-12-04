#pragma once

#include <array>
#include <cstdint>
#include <exception>
#include <stdexcept>
#include <thread>

namespace module_globals_probe
{
    inline std::array<std::int32_t, 16> events{};
    inline std::int32_t count = 0;

    inline std::int32_t Record(std::int32_t value)
    {
        if (count >= static_cast<std::int32_t>(events.size()))
            throw std::runtime_error("module global probe overflow");
        events[count++] = value;
        return value;
    }

    template <class Callback> std::int32_t OnThread(Callback callback)
    {
        std::int32_t result = 0;
        std::exception_ptr failure;
        std::thread worker{[&]
                           {
                               try
                               {
                                   result = callback();
                               }
                               catch (...)
                               {
                                   failure = std::current_exception();
                               }
                           }};
        worker.join();
        if (failure)
            std::rethrow_exception(failure);
        return result;
    }

    inline std::int32_t Fail()
    {
        throw std::runtime_error("module global probe initializer failure");
    }
} // namespace module_globals_probe

#if defined(_WIN32)
#define WIO_GLOBAL_PROBE_EXPORT __declspec(dllexport)
#else
#define WIO_GLOBAL_PROBE_EXPORT __attribute__((visibility("default")))
#endif

extern "C" WIO_GLOBAL_PROBE_EXPORT std::int32_t WioGlobalProbeCount()
{
    return module_globals_probe::count;
}

extern "C" WIO_GLOBAL_PROBE_EXPORT std::int32_t WioGlobalProbeEvent(std::int32_t index)
{
    return index >= 0 && index < module_globals_probe::count ? module_globals_probe::events[index] : -1;
}

#undef WIO_GLOBAL_PROBE_EXPORT
