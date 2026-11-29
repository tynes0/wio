#include <wio_native_sdk.h>
#include <iostream>
#include <memory>

extern "C" const WioSdkModuleSessionApi* ExampleSessionSessionApi() noexcept;

void verify(wio::sdk::NativeModule first, wio::sdk::NativeModule second)
{
    first.start();
    second.start();
    if (first.invoke("Bump").asInteger() != 11 || second.invoke("Read").asInteger() != 10)
        throw std::runtime_error("Session state was not isolated");

    first.update(0.5);
    auto snapshot = first.saveState();
    second.restoreState(snapshot);
    if (second.invoke("Bump").asInteger() != 13)
        throw std::runtime_error("State transfer failed");

    first.stop();
    second.stop();
}

int main(int argc, char* argv[])
{
    try
    {
        if (argc != 2)
            throw std::runtime_error("Expected the shared module path");

        const auto path = std::filesystem::u8path(argv[1]);
        verify(wio::sdk::NativeModule::open(path), wio::sdk::NativeModule::open(path));
        auto owner = std::make_shared<int>(0);
        const auto& api = *ExampleSessionSessionApi();
        verify(wio::sdk::NativeModule::attachSession(api, owner),
               wio::sdk::NativeModule::attachSession(api, owner));
        wio::sdk::NativeModule::collectSessions();
        std::cout << "Shared/static session state and restore: OK\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
