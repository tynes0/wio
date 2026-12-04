#pragma once

#include "wio_native_abi.h"
#include <stdexcept>
#include <string>
#include <utility>

// Optional additive sidecar; existing SDK/native value descriptors are unchanged.
inline constexpr std::uint32_t WIO_MODULE_GLOBALS_API_VERSION = 1;
struct WioModuleGlobalsApi
{
    std::uint32_t version;
    std::uint32_t size;
    WioNativeAbiStatus (*acquire)(WioNativeAbiFailure*) noexcept;
    WioNativeAbiStatus (*release)(WioNativeAbiFailure*) noexcept;
};
using WioGetModuleGlobalsApiFn = const WioModuleGlobalsApi* (*)() noexcept;

namespace wio::native_abi
{
    class ModuleGlobalLease final
    {
    public:
        ModuleGlobalLease() = default;
        ModuleGlobalLease(const ModuleGlobalLease&) = delete;
        ModuleGlobalLease& operator=(const ModuleGlobalLease&) = delete;
        ModuleGlobalLease(ModuleGlobalLease&& other) noexcept : api_(std::exchange(other.api_, nullptr))
        {
        }
        ModuleGlobalLease& operator=(ModuleGlobalLease&& other) noexcept
        {
            if (this != &other)
            {
                reset();
                api_ = std::exchange(other.api_, nullptr);
            }
            return *this;
        }
        ~ModuleGlobalLease()
        {
            reset();
        }

        void acquire(const WioModuleGlobalsApi* api)
        {
            if (api_)
                throw std::runtime_error("module global lease is already acquired");
            if (!api || api->version != WIO_MODULE_GLOBALS_API_VERSION || api->size < sizeof(WioModuleGlobalsApi) ||
                !api->acquire || !api->release)
                throw std::runtime_error("invalid Wio module globals sidecar");
            WioNativeAbiFailure failure{};
            if (api->acquire(&failure) != WIO_NATIVE_ABI_OK)
            {
                struct FailureRelease
                {
                    const WioModuleGlobalsApi* api;
                    ~FailureRelease()
                    {
                        (void)api->release(nullptr);
                    }
                } releaseFailure{api};
                std::string message = "Wio module global initialization failed";
                if (failure.message.data && failure.message.size)
                    message +=
                        ": " + std::string(reinterpret_cast<const char*>(failure.message.data), failure.message.size);
                // Failed initialization has already rolled back its cells.
                // Release any retained exception while producer code is live.
                throw std::runtime_error(message);
            }
            api_ = api;
        }

        void reset() noexcept
        {
            if (const auto* api = std::exchange(api_, nullptr))
            {
                WioNativeAbiFailure failure{};
                (void)api->release(&failure);
            }
        }

        explicit operator bool() const noexcept
        {
            return api_ != nullptr;
        }

    private:
        const WioModuleGlobalsApi* api_ = nullptr;
    };
} // namespace wio::native_abi
