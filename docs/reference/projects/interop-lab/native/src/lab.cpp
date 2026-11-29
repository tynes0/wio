#include "lab.h"

namespace lab
{
    void Add(Reading& reading, const std::int32_t amount)
    {
        reading.value += amount;
    }

    std::int32_t Read(const Reading& reading)
    {
        return reading.value;
    }
}
