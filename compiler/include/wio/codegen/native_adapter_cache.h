#pragma once

#include <filesystem>
#include <string>

namespace wio::codegen
{
    // Process-owned OS lock: a crashed builder does not leave a stale lease.
    // The lock file is intentionally retained, so waiters share one identity.
    class NativeBuildLock final
    {
    public:
        explicit NativeBuildLock(const std::filesystem::path& output);
        ~NativeBuildLock();
        NativeBuildLock(const NativeBuildLock&) = delete;
        NativeBuildLock& operator=(const NativeBuildLock&) = delete;

    private:
        void* handle_ = nullptr;
        int descriptor_ = -1;
    };

    // Bounded, project-local, single-entry cache. Callers hold NativeBuildLock
    // through validation, copying and publication. No consumer uses the mutable
    // cache file directly: each request gets its own producer/bytecode cohort.
    class NativeAdapterCache final
    {
    public:
        explicit NativeAdapterCache(const std::filesystem::path& directory);
        [[nodiscard]] bool restore(const std::string& key, const std::filesystem::path& destination) const;
        void store(const std::string& key, const std::filesystem::path& artifact) const;
        [[nodiscard]] const std::filesystem::path& directory() const noexcept;

    private:
        std::filesystem::path directory_;
    };

    class NativeBuildCohort final
    {
    public:
        NativeBuildCohort(const std::filesystem::path& directory, const std::filesystem::path& nativeFilename);
        ~NativeBuildCohort();
        void stage(const std::filesystem::path& producer, const std::filesystem::path& bytecode);
        void commit();

    private:
        std::filesystem::path directory_;
        std::filesystem::path producer_;
        std::filesystem::path bytecode_;
        std::filesystem::path receipt_;
        bool committed_ = false;
    };
} // namespace wio::codegen
