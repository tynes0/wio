#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <unordered_map>
#include "wio/common/source_module.h"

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
        std::vector<std::string> exportedModules;
    };

    // Value-owned import context, independent of the CLI, analyzer and backends.
    // Manifest parsing stays in the Wio CLI. This API neither writes caches nor
    // initializes a package's native runtime.
    class SourcePackages
    {
    public:
        void add(SourcePackage package);
        // A dependency edge enables strict per-owner lookup. "." denotes
        // consumer files outside registered source packages. Add all packages
        // first, then edges, then validate before frontend analysis.
        void addDependency(const std::string& owner, const std::string& dependency);
        void validate() const;
        [[nodiscard]] bool empty() const { return packages_.empty(); }

        // nullopt permits legacy resolution only for files outside registered
        // packages. An owned unresolved import is an error, never a fallthrough
        // into another package or a global --module-dir directory.
        [[nodiscard]] std::optional<std::filesystem::path>
        resolve(const std::string& module, const std::filesystem::path& importingDirectory) const;

        [[nodiscard]] static bool validName(const std::string& name);

        // Package publicity is separate from declaration/member accessibility.
        // Returns false for already-loaded internal symbols as well as imports.
        [[nodiscard]] bool canAccess(const std::string& useFile, const std::string& declarationFile) const;
        [[nodiscard]] bool owns(const std::string& file) const { return !empty() && fileOwner(file).has_value(); }
        [[nodiscard]] std::vector<common::SourceModule> modules() const;
        [[nodiscard]] std::optional<std::filesystem::path> canonicalSource(const std::string& file) const;

    private:
        std::vector<SourcePackage> packages_;
        std::vector<std::vector<std::filesystem::path>> exportedFiles_;
        bool explicitGraph_ = false;
        std::unordered_map<std::string, std::vector<std::string>> dependencies_;
        [[nodiscard]] bool mayUse(const SourcePackage* owner, const SourcePackage& dependency) const;
        struct FileOwner
        {
            std::size_t package;
            std::filesystem::path canonicalPath;
            bool external = false;
        };
        mutable std::unordered_map<std::string, std::optional<FileOwner>> files_;
        [[nodiscard]] std::optional<FileOwner> fileOwner(const std::string& file) const;
    };
} // namespace wio::frontend
