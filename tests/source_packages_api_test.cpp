#include "wio/frontend/source_packages.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <algorithm>

namespace
{
    namespace fs = std::filesystem;
    using wio::frontend::SourcePackageError;
    using wio::frontend::SourcePackages;

    void require(bool condition, const char* message)
    {
        if (!condition)
        {
            throw std::runtime_error(message);
        }
    }

    template <typename Operation> void rejects(Operation operation, const std::string& text)
    {
        try
        {
            operation();
        }
        catch (const SourcePackageError& error)
        {
            require(std::string(error.what()).find(text) != std::string::npos, "Wrong package diagnostic");
            return;
        }

        throw std::runtime_error("Invalid package operation was accepted");
    }

    void write(const fs::path& file)
    {
        fs::create_directories(file.parent_path());
        std::ofstream stream(file);
        stream << "// Resolver fixture\n";
        require(static_cast<bool>(stream), "Could not write resolver fixture");
    }
} // namespace

int main(int argc, char** argv)
{
    fs::path root;
    try
    {
        require(argc == 2, "Expected a scratch parent");
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        root = fs::path(argv[1]) / ("package-api-" + std::to_string(stamp));
        fs::create_directories(root.parent_path());
        require(fs::create_directory(root), "Scratch directory must be new and private");
        const auto alpha = root / "alpha";
        const auto beta = root / "beta";
        for (const auto& file : {alpha / "Facade.wio", alpha / "Core.wio", alpha / "Nested/Leaf.wio",
                                 beta / "Facade.wio", beta / "Core.wio", root / "Core.wio"})
        {
            write(file);
        }

        SourcePackages packages;
        require(!packages.resolve("Legacy", root), "Empty context must preserve legacy resolution");
        packages.add({"Alpha", alpha, alpha / "Facade.wio"});
        packages.add({"Beta", beta, beta / "Facade.wio"});
        require(packages.resolve("Alpha", root) == fs::canonical(alpha / "Facade.wio"), "Facade mismatch");
        require(packages.resolve("Core", alpha / "Nested") == fs::canonical(alpha / "Core.wio"),
                "Nested short import lost its package owner");
        require(packages.resolve("Core", beta) == fs::canonical(beta / "Core.wio"), "Package filenames collided");
        require(packages.resolve("Alpha/Core", alpha) == fs::canonical(alpha / "Core.wio"), "Self-prefix mismatch");
        require(!packages.resolve("Legacy", root), "Legacy caller was incorrectly package-owned");
        rejects([&] { packages.resolve("Missing", alpha); }, "owning package");
        rejects([&] { packages.resolve("Beta", alpha); }, "no declared dependency");
        rejects([&] { packages.resolve("Alpha/Core", root); }, "internal to package");
        require(!packages.canAccess((root / "Core.wio").string(), (alpha / "Core.wio").string()),
                "Loaded internal symbol leaked to the caller");
        require(packages.canAccess((root / "Core.wio").string(), (alpha / "Facade.wio").string()),
                "Facade symbol was not public");
        require(packages.canAccess((alpha / "Nested/Leaf.wio").string(), (alpha / "Core.wio").string()),
                "Owning package lost internal symbol access");
        rejects([&] { packages.add({"Again", alpha, alpha / "Facade.wio"}); }, "Duplicate");
        rejects([&] { packages.add({"std", beta, beta / "Facade.wio"}); }, "reserved");

        SourcePackages invalidFacade;
        rejects([&] { invalidFacade.add({"Escape", alpha, beta / "Facade.wio"}); }, "inside its source root");
        require(SourcePackages::validName("WioWindow_2") && !SourcePackages::validName("Wio-Window") &&
                    !SourcePackages::validName("2Window") && !SourcePackages::validName("Std"),
                "Package name contract drifted");

        // The current project may use its own registered direct dependencies.
        SourcePackages project;
        project.add({"Alpha", alpha, alpha / "Facade.wio", true});
        project.add({"Beta", beta, beta / "Facade.wio"});
        require(project.resolve("Beta", alpha) == fs::canonical(beta / "Facade.wio"), "Project dependency rejected");

        SourcePackages exports;
        exports.add({"Alpha", alpha, alpha / "Facade.wio", false, {"Nested/Leaf"}});
        require(exports.resolve("Alpha/Nested/Leaf", root) == fs::canonical(alpha / "Nested/Leaf.wio"),
                "Explicit public submodule rejected");
        require(exports.canAccess((root / "Core.wio").string(), (alpha / "Nested/Leaf.wio").string()),
                "Exported symbol rejected");
        rejects([&] { exports.resolve("Alpha/Core", root); }, "internal to package");
        rejects([&] { exports.resolve("Alpha/../Core", root); }, "Invalid source module");
        require(exports.owns((alpha / "Nested/Leaf.wio").string()), "Owned module metadata missing");
        const auto metadata = exports.modules();
        require(std::ranges::any_of(metadata, [](const auto& module)
                                   { return module.identity == "Alpha:Nested/Leaf" && module.externallyVisible; }),
                "Canonical module ownership identity missing");

        // Only our exclusively created temporary directory is recoverable output.
        fs::remove_all(root);
        std::cout << "Source-package API: standalone ownership/facade/isolation contracts passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << "\nPreserved resolver fixture: " << root << '\n';
        return 1;
    }
}
