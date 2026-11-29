#pragma once

#include <bit>
#include <cstdint>

struct ParityPoint
{
    double x;
    double y;
};

inline std::uint64_t ParityDoubleBits(double value)
{
    return std::bit_cast<std::uint64_t>(value);
}

inline double ParityFloatReference(float left, float right, int operation)
{
    volatile float result = 0;
    switch (operation)
    {
    case 0:
        result = left + right;
        break;
    case 1:
        result = left - right;
        break;
    case 2:
        result = left * right;
        break;
    default:
        result = left / right;
        break;
    }

    return result;
}
