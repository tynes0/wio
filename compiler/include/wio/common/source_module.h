#pragma once

#include <string>

namespace wio::common
{
    // Source ownership, not a binary module/DLL or a realm. Identity excludes
    // the checkout root and import alias; physicalPath is provenance only.
    struct SourceModule
    {
        std::string package;
        std::string identity;
        std::string physicalPath;
        bool externallyVisible = false;
    };
}
