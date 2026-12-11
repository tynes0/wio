#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace wio::frontend
{
    class SourcePackageError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    struct SourcePackage
    {
        std::string name;
        std::filesystem::path sourceRoot;
        std::filesystem::path facade;
        bool project = false;
    };

    // Value-owned import context, independent of the CLI, analyzer and backends.
    // Manifest parsing stays in the Wio CLI. This API neither writes caches nor
    // initializes a package's native runtime.
    class SourcePackages
    {
    public:
        void add(SourcePackage package);

        // nullopt permits legacy resolution only for files outside registered
        // packages. An owned unresolved import is an error, never a fallthrough
        // into another package or a global --module-dir directory.
        [[nodiscard]] std::optional<std::filesystem::path>
        resolve(const std::string& module, const std::filesystem::path& importingDirectory) const;

        [[nodiscard]] static bool validName(const std::string& name);

    private:
        std::vector<SourcePackage> packages_;
    };
} // namespace wio::frontend
