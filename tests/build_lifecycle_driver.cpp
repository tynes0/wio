#include "entry_args.h"
#include "std_fs.h"
#include "std_process.h"
#include "detail/owned_process.h"
#include "wio_build_paths.h"
#include "wio_package_transaction.h"
#include <iostream>

int main(int argc, char** argv)
{
    wio::process_control::CancellationScope cancellation;
    const auto arguments = wio::runtime::CollectEntryArguments(argc, argv);
    if (const char* heartbeat = std::getenv("WIO_TEST_BACKEND_HEARTBEAT"))
    {
        std::ofstream(std::filesystem::u8path(heartbeat)) << "wrapper ready";
        while (!wio::process_control::cancelled())
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return 130;
    }
    if (arguments.size() < 3)
        return 2;
    if (arguments[1] == "alias")
    {
        std::cout << wio::build_paths::DirectoryAlias(arguments[2]);
        return 0;
    }
    if (arguments[1] == "package")
    {
        try
        {
            wio::package_transaction::Transaction transaction(arguments[2], "wio-fixture", true);
            const auto root = transaction.workRoot / "wio-fixture";
            std::filesystem::create_directory(root);
            std::ofstream(root / "WIO_PACKAGE_INFO.json") << "new package";
            if (arguments.size() > 3 && arguments[3] != "abort")
            {
                std::ofstream(transaction.workRoot / "wio-fixture-installer.ps1") << "installer";
                transaction.commit(arguments[3] == "incomplete");
            }
            return 0;
        }
        catch (const std::exception& exception)
        {
            std::cerr << exception.what();
            return 1;
        }
    }
    if (arguments[1] == "copy" && arguments.size() == 4)
    {
        std::int32_t error = 0;
        std::int64_t nativeError = 0;
        std::string message;
        const bool copied = wio::runtime::std_fs::TryCopyRecursiveResult(arguments[2], arguments[3], error, nativeError, message);
        if (!copied) std::cerr << message;
        return copied ? 0 : 1;
    }
    if (arguments[1] == "remove")
    {
        std::int32_t error = 0;
        std::int64_t nativeError = 0;
        std::string message;
        const bool removed = wio::runtime::std_fs::TryRemoveAllResult(arguments[2], error, nativeError, message);
        if (!removed)
            std::cerr << message;
        return removed ? 0 : 1;
    }
    const std::vector<std::string> childArguments(arguments.begin() + 3, arguments.end());
    int code = -1, nativeError = 0;
    std::string message, output;
    wio::runtime::std_process::ProcessError error{};
    const bool success = arguments[1] == "capture"
                             ? wio::runtime::std_process::TryRunCapture(arguments[2], childArguments, {}, code, output,
                                                                        error, nativeError, message)
                             : wio::runtime::std_process::TryRunResult(arguments[2], childArguments, {}, code, error,
                                                                       nativeError, message);
    std::cout << output;
    if (!success)
        std::cerr << message;
    return success ? code : 1;
}
