#pragma once

#include <filesystem>
#include <array>
#include <string>
#include <string_view>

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
        [[nodiscard]] bool restoreSource(const std::string& key, std::string& cpp) const;
        void storeSource(const std::string& key, const std::string& cpp) const;
        [[nodiscard]] static std::string sourceKey(std::string_view emissionIdentity,
                                                   const std::filesystem::path& generator,
                                                   std::string_view configuration);
        static constexpr std::array<std::string_view, 5> ownedFiles{"owner-v1", "entry-v1", "producer-v1", "source-v1",
                                                                    "source-entry-v1"};
        [[nodiscard]] const std::filesystem::path& directory() const noexcept;

    private:
        std::filesystem::path directory_;
        [[nodiscard]] bool restoreBytes(const std::string& key, std::string& bytes, bool source) const;
        void storeBytes(const std::string& key, const std::string& bytes, bool source) const;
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
