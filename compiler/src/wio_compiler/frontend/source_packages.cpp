#include "wio/frontend/source_packages.h"
#include "wio/common/filesystem/filesystem.h"
#include "wio/physical_path.h"

#include <algorithm>
#include <cctype>
#include <set>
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

        bool validModulePath(const std::string& module)
        {
            if (module.empty()) return false;
            std::size_t start = 0;
            while (start < module.size())
            {
                const auto end = module.find('/', start);
                const auto part = module.substr(start, end == std::string::npos ? end : end - start);
                if (part.empty() || !std::all_of(part.begin(), part.end(), [](unsigned char c)
                    { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                             (c >= '0' && c <= '9') || c == '_'; })) return false;
                if (part.front() >= '0' && part.front() <= '9') return false;
                if (end == std::string::npos) return true;
                start = end + 1;
            }
            return false;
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

        std::vector<std::filesystem::path> exportedFiles;
        for (const auto& module : package.exportedModules)
        {
            if (!validModulePath(module))
                throw SourcePackageError("Invalid exported module path in package '" + package.name + "': " + module);
            const auto path = sourceFile(package.sourceRoot / filesystem::fromUtf8(module + ".wio"), package);
            if (!path)
                throw SourcePackageError("Exported module was not found in package '" + package.name + "': " + module);
            exportedFiles.push_back(*path);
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
        exportedFiles_.push_back(std::move(exportedFiles));
        files_.clear();
    }

    void SourcePackages::addDependency(const std::string& owner, const std::string& dependency)
    {
        const auto registered = [&](const std::string& name)
        {
            return std::ranges::any_of(packages_, [&](const auto& package) { return package.name == name; });
        };
        if ((owner != "." && !registered(owner)) || !registered(dependency))
        {
            throw SourcePackageError("Dependency binding refers to an unknown source package: " + owner + "=" + dependency);
        }

        auto& targets = dependencies_[owner];
        if (std::ranges::find(targets, dependency) != targets.end())
        {
            throw SourcePackageError("Duplicate declared package dependency: " + owner + "=" + dependency);
        }

        targets.push_back(dependency);
        explicitGraph_ = true;
    }

    void SourcePackages::validate() const
    {
        if (!explicitGraph_)
        {
            return;
        }

        std::unordered_map<std::string, std::size_t> pending;
        pending.emplace(".", 0);
        for (const auto& package : packages_) pending.emplace(package.name, 0);
        for (const auto& [owner, targets] : dependencies_)
        {
            for (const auto& target : targets)
            {
                ++pending.at(target);
            }
        }

        std::set<std::string> ready;
        for (const auto& [name, count] : pending)
        {
            if (count == 0)
            {
                ready.insert(name);
            }
        }

        std::size_t visited = 0;
        while (!ready.empty())
        {
            const auto name = *ready.begin();
            ready.erase(ready.begin());
            ++visited;
            const auto found = dependencies_.find(name);
            if (found == dependencies_.end())
            {
                continue;
            }

            for (const auto& target : found->second)
            {
                if (--pending.at(target) == 0)
                {
                    ready.insert(target);
                }
            }
        }

        if (visited != pending.size())
        {
            throw SourcePackageError("Source package dependency cycle detected.");
        }
    }

    bool SourcePackages::mayUse(const SourcePackage* owner, const SourcePackage& dependency) const
    {
        if (owner == &dependency)
        {
            return true;
        }

        if (!explicitGraph_)
        {
            return !owner || owner->project;
        }

        const auto found = dependencies_.find(owner ? owner->name : ".");
        return found != dependencies_.end() &&
            std::ranges::find(found->second, dependency.name) != found->second.end();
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

            if (!mayUse(owner, package))
            {
                // A globally registered transitive package must not steal an
                // author's identically named local source module.
                if (owner)
                {
                    for (const auto& root : {directory, owner->sourceRoot})
                    {
                        if (auto local = sourceFile(root / filesystem::fromUtf8(module + ".wio"), *owner))
                        {
                            return local;
                        }
                    }
                }
                throw SourcePackageError("Package '" + (owner ? owner->name : std::string("<project>")) +
                                         "' has no declared dependency on '" + prefix + "'.");
            }

            if (separator == std::string::npos)
            {
                return package.facade;
            }

            const auto submodule = module.substr(separator + 1);
            if (!validModulePath(submodule))
            {
                throw SourcePackageError("Invalid source module path: " + module);
            }

            if (owner != &package && std::ranges::find(package.exportedModules, submodule) == package.exportedModules.end())
            {
                throw SourcePackageError("Module is internal to package '" + prefix + "': " + submodule);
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

    std::optional<SourcePackages::FileOwner> SourcePackages::fileOwner(const std::string& file) const
    {
        if (const auto cached = files_.find(file); cached != files_.end()) return cached->second;
        std::optional<FileOwner> result;
        if (!file.empty())
        {
            const auto canonical = canonicalPackagePath(filesystem::fromUtf8(file));
            for (std::size_t index = 0; index < packages_.size(); ++index)
            {
                const auto& package = packages_[index];
                if (!inside(canonical, package.sourceRoot)) continue;
                if (result && packages_[result->package].sourceRoot.native().size() >= package.sourceRoot.native().size()) continue;
                bool external = canonical == package.facade;
                external = external || std::ranges::find(exportedFiles_[index], canonical) != exportedFiles_[index].end();
                result = FileOwner{index, canonical, external};
            }
        }
        files_.emplace(file, result);
        return result;
    }

    bool SourcePackages::canAccess(const std::string& useFile, const std::string& declarationFile) const
    {
        if (packages_.empty() || useFile.empty() || declarationFile.empty() || useFile == declarationFile) return true;
        const auto declaration = fileOwner(declarationFile);
        if (!declaration) return true;
        const auto use = fileOwner(useFile);
        if (use && use->package == declaration->package) return true;
        return declaration->external && mayUse(use ? &packages_[use->package] : nullptr, packages_[declaration->package]);
    }

    std::optional<std::filesystem::path> SourcePackages::canonicalSource(const std::string& file) const
    {
        if (empty()) return std::nullopt;
        const auto owner = fileOwner(file);
        return owner ? std::optional{owner->canonicalPath} : std::nullopt;
    }

    std::vector<common::SourceModule> SourcePackages::modules() const
    {
        std::vector<common::SourceModule> result;
        for (const auto& [file, owner] : files_)
        {
            if (!owner) continue;
            const auto& package = packages_[owner->package];
            auto relative = owner->canonicalPath.lexically_relative(package.sourceRoot);
            relative.replace_extension();
            const auto identity = package.name + ":" + filesystem::toGenericUtf8(relative);
            if (std::ranges::any_of(result, [&](const auto& module) { return module.identity == identity; })) continue;
            result.push_back({package.name, identity, filesystem::toUtf8(owner->canonicalPath), owner->external});
        }
        std::ranges::sort(result, {}, &common::SourceModule::identity);
        return result;
    }
} // namespace wio::frontend
