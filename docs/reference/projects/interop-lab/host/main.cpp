#include <wio_native_sdk.h>
#include <array>
#include <iostream>

int main(int argc, char* argv[])
{
    try
    {
        if (argc != 2)
            throw std::runtime_error("Expected the built module path");

        auto module = wio::sdk::NativeModule::open(std::filesystem::u8path(argv[1]));
        module.start();
        std::array arguments{wio::sdk::NativeValue::integer(40)};
        auto answer = module.invoke("Compute", arguments);
        auto greeting = module.invoke("Greeting");
        std::cout << greeting.asString() << '\n' << answer.asInteger() << '\n';
        return answer.asInteger() == 42 ? 0 : 1;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
