#include "native_support.h"

#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

int main()
{
#ifdef _WIN32
    using namespace wio::driver::detail;
    const std::vector<std::string> values{
        "", "plain", "two words", "C:\\include\\", "C:\\two words\\",
        "quoted\"value", "slashes\\\\\"quote", "tab\tvalue",
    };
    for (const auto& value : values)
    {
        const std::string command = "tool.exe " + quoteCommand(value) + " after";
        const std::wstring wide(command.begin(), command.end());
        int count = 0;
        auto** arguments = CommandLineToArgvW(wide.c_str(), &count);
        const std::wstring expected(value.begin(), value.end());
        const bool valid = arguments && count == 3 && arguments[1] == expected &&
                           std::wstring{arguments[2]} == L"after";
        LocalFree(arguments);
        if (!valid)
        {
            std::cerr << "Command argument round trip failed: " << command << '\n';
            return 1;
        }
    }

    const std::string directory = "C:\\include directory\\";
    const std::string command = "tool.exe -I" + quotePath(directory) + " -lglfw3 after";
    const std::wstring wide(command.begin(), command.end());
    int count = 0;
    auto** arguments = CommandLineToArgvW(wide.c_str(), &count);
    const bool valid = arguments && count == 4 &&
                       std::wstring{arguments[1]} == L"-IC:\\include directory\\" &&
                       std::wstring{arguments[2]} == L"-lglfw3" && std::wstring{arguments[3]} == L"after";
    LocalFree(arguments);
    if (!valid)
    {
        std::cerr << "Trailing directory separator absorbed linker arguments\n";
        return 1;
    }
#endif
    return 0;
}
