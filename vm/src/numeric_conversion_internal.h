#pragma once

#include "wio/vm/value.h"
#include <fit.h>

#include <cmath>
#include <type_traits>

namespace wio::vm::detail
{
    // Native generated code and the VM use the same finite numeric-fit policy.
    // The VM's Value keeps integers at full width; never compare them via double.
    template <typename Destination> bool numericFit(const Value& source, Value& result)
    {
        const auto convert = [&](const auto value)
        {
            const Destination fitted = wio::FitNumeric<Destination>(value);
            if constexpr (std::is_floating_point_v<Destination>)
                result = Value::floating(fitted);
            else if constexpr (std::is_signed_v<Destination>)
                result = Value::signedInteger(fitted);
            else
                result = Value::unsignedInteger(fitted);
        };

        switch (source.kind())
        {
        case Value::Kind::SignedInteger:
            convert(source.asSignedInteger());
            return true;
        case Value::Kind::UnsignedInteger:
            convert(source.asUnsignedInteger());
            return true;
        case Value::Kind::Float64:
            // Preserve the existing VM diagnostic instead of casting NaN to an
            // integer. The full non-finite language contract is a separate task.
            if constexpr (std::is_integral_v<Destination>)
                if (std::isnan(source.asFloat64()))
                    return false;
            convert(source.asFloat64());
            return true;
        default:
            return false;
        }
    }
} // namespace wio::vm::detail
