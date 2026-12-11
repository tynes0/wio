#include "wio/frontend/source_packages.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/physical_path.h"

#include <algorithm>
#include <cctype>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace wio::frontend
{
    namespace
    {
        bool sameComponent(const std::filesystem::path& left, const std::filesystem::path& right)
        {
#ifdef _WIN32
            const auto& a = left.native();
            const auto& b = right.native();
            return CompareStringOrdinal(a.data(), static_cast<int>(a.size()), b.data(), static_cast<int>(b.size()),
                                        TRUE) == CSTR_EQUAL;
#else
            return left == right;
#endif
        }

        bool inside(const std::filesystem::path& path, const std::filesystem::path& root)
        {
            auto component = path.begin();
            for (const auto& parent : root)
            {
                if (component == path.end() || !sameComponent(*component, parent))
                {
                    return false;
                }

                ++component;
            }

            return true;
        }

        std::filesystem::path canonicalPackagePath(const std::filesystem::path& path)
        {
            try
            {
                return paths::canonicalExisting(path);
            }
            catch (const std::exception& error)
            {
                throw SourcePackageError("Package path cannot be resolved: " + filesystem::toUtf8(path) + ": " +
                                         error.what());
            }
        }

        std::optional<std::filesystem::path> sourceFile(const std::filesystem::path& candidate,
                                                        const SourcePackage& owner)
        {
            std::error_code error;
            if (!std::filesystem::is_regular_file(candidate, error))
            {
                return std::nullopt;
            }

            auto result = canonicalPackagePath(candidate);
            if (!inside(result, owner.sourceRoot))
            {
                throw SourcePackageError("Import escapes source root of package '" + owner.name +
                                         "': " + filesystem::toUtf8(candidate));
            }

            return result;
        }
    } // namespace

    bool SourcePackages::validName(const std::string& name)
    {
        if (name.empty() || name == "std" || name == "Std" || name == "cpp" || name == "Cpp")
        {
            return false;
        }

        const auto letter = [](unsigned char c)
        { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
        if (!letter(static_cast<unsigned char>(name.front())))
        {
            return false;
        }

        return std::all_of(name.begin(), name.end(),
                           [&](unsigned char c) { return letter(c) || (c >= '0' && c <= '9'); });
    }

    void SourcePackages::add(SourcePackage package)
    {
        if (!validName(package.name))
        {
            throw SourcePackageError("Invalid or reserved source package name: " + package.name);
        }

        package.sourceRoot = canonicalPackagePath(package.sourceRoot);
        package.facade = canonicalPackagePath(package.facade);
        if (!std::filesystem::is_directory(package.sourceRoot) || !std::filesystem::is_regular_file(package.facade) ||
            package.facade.extension() != ".wio" || !inside(package.facade, package.sourceRoot))
        {
            throw SourcePackageError("Package '" + package.name + "' requires a .wio facade inside its source root.");
        }

        for (const auto& existing : packages_)
        {
            if (existing.name == package.name || std::filesystem::equivalent(existing.sourceRoot, package.sourceRoot))
            {
                throw SourcePackageError("Duplicate source package identity or source root: " + package.name);
            }

            if (existing.project && package.project)
            {
                throw SourcePackageError("Only one source package may own the current project.");
            }
        }

        packages_.push_back(std::move(package));
    }

    std::optional<std::filesystem::path> SourcePackages::resolve(const std::string& module,
                                                                 const std::filesystem::path& importingDirectory) const
    {
        if (packages_.empty())
        {
            return std::nullopt;
        }

        const auto directory = canonicalPackagePath(importingDirectory);
        const SourcePackage* owner = nullptr;
        for (const auto& package : packages_)
        {
            if (inside(directory, package.sourceRoot) &&
                (!owner || package.sourceRoot.native().size() > owner->sourceRoot.native().size()))
            {
                owner = &package;
            }
        }

        const auto separator = module.find('/');
        const auto prefix = module.substr(0, separator);
        for (const auto& package : packages_)
        {
            if (package.name != prefix)
            {
                continue;
            }

            if (owner && owner != &package && !owner->project)
            {
                throw SourcePackageError("Package '" + owner->name + "' has no declared dependency on '" + prefix +
                                         "'. Transitive package dependencies are not supported in this patch.");
            }

            if (separator == std::string::npos)
            {
                return package.facade;
            }

            if (owner != &package)
            {
                throw SourcePackageError("Only facade imports are supported externally in 0.20.31: " + prefix);
            }

            const auto relative = filesystem::fromUtf8(module.substr(separator + 1) + ".wio");
            if (auto resolved = sourceFile(package.sourceRoot / relative, package))
            {
                return resolved;
            }

            throw SourcePackageError("Module was not found in package '" + prefix + "': " + module);
        }

        if (!owner)
        {
            return std::nullopt;
        }

        const auto relative = filesystem::fromUtf8(module + ".wio");
        for (const auto& root : {directory, owner->sourceRoot})
        {
            if (auto resolved = sourceFile(root / relative, *owner))
            {
                return resolved;
            }
        }

        throw SourcePackageError("Module was not found in owning package '" + owner->name + "': " + module +
                                 " (global module directories are not searched)");
    }
} // namespace wio::frontend
