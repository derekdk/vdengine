#pragma once

/**
 * @file NumericUtils.h
 * @brief Numeric range checks for engine code.
 */

#include <concepts>
#include <limits>

namespace vde {

/**
 * @brief Check whether a floating-point value is within the inclusive finite range of To.
 *
 * Rejects NaN and infinity. Does not check for precision loss or rounding to zero.
 */
template <std::floating_point To, std::floating_point From>
[[nodiscard]] constexpr bool isInFiniteFloatRange(From value) noexcept {
    constexpr auto limit = (std::numeric_limits<To>::max)();
    return value >= -limit && value <= limit;
}

}  // namespace vde
