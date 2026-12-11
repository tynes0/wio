#pragma once

// Private self-hosted CLI adapter, not a new std/SDK path API.
#include "wio/physical_path.h"

namespace wio::source_package_paths
{
    inline bool Canonical(const std::string& value, bool allowMissing, std::string& output, std::string& error)
    {
        try
        {
            const auto input = std::filesystem::u8path(value);
            const auto resolved = allowMissing ? paths::canonicalDestination(input) : paths::canonicalExisting(input);
            const auto encoded = resolved.u8string();
            output.assign(encoded.begin(), encoded.end());
            error.clear();
            return true;
        }
        catch (const std::exception& failure)
        {
            output.clear();
            error = failure.what();
            return false;
        }
    }
} // namespace wio::source_package_paths
