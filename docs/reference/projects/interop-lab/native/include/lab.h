#pragma once
#include <cstdint>

namespace lab
{
    struct Reading
    {
        std::int32_t value;
    };

    void Add(Reading& reading, std::int32_t amount);

    std::int32_t Read(const Reading& reading);
}
