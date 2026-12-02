#include <cstdint>
#include <iostream>
#include <string_view>

#include <wio_sdk.h>

#ifndef WIO_EXPECTED_PRODUCT_VERSION
#error "WIO_EXPECTED_PRODUCT_VERSION must be supplied by the build."
#endif

int main()
{
    static_assert(WIO_SDK_VERSION_MAJOR == WIO_EXPECTED_VERSION_MAJOR);
    static_assert(WIO_SDK_VERSION_MINOR == WIO_EXPECTED_VERSION_MINOR);
    static_assert(WIO_SDK_VERSION_PATCH == WIO_EXPECTED_VERSION_PATCH);
    static_assert(wio::sdk::product_version.major == WIO_SDK_VERSION_MAJOR);
    static_assert(wio::sdk::product_version.minor == WIO_SDK_VERSION_MINOR);
    static_assert(wio::sdk::product_version.patch == WIO_SDK_VERSION_PATCH);
    constexpr std::string_view expectedVersion{WIO_EXPECTED_PRODUCT_VERSION};
    constexpr auto suffix = expectedVersion.find_first_of("-+");
    constexpr bool expectedPrerelease = suffix != std::string_view::npos && expectedVersion[suffix] == '-';
    static_assert(wio::sdk::product_version.is_prerelease() == expectedPrerelease);

    if (wio::sdk::product_version_string != WIO_EXPECTED_PRODUCT_VERSION)
    {
        std::cerr << "SDK product version " << wio::sdk::product_version_string << " does not match Wio "
                  << WIO_EXPECTED_PRODUCT_VERSION << ".\n";
        return 1;
    }

    if (WIO_MODULE_API_DESCRIPTOR_VERSION != 11u)
    {
        std::cerr << "Unexpected module ABI descriptor version.\n";
        return 2;
    }

    std::cout << "Wio SDK " << wio::sdk::product_version_string << " (ABI descriptor "
              << WIO_MODULE_API_DESCRIPTOR_VERSION << ")\n";
    return 0;
}
