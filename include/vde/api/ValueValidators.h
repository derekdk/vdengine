#pragma once

/**
 * @file ValueValidators.h
 * @brief Composable numeric constraints for typed definition lookups.
 */

#include <concepts>
#include <iomanip>
#include <limits>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace vde {

/**
 * @brief A const-callable predicate with a human-readable failure constraint.
 */
template <typename Validator, typename T>
concept ValueValidator = requires(const Validator& validator, const T& value) {
    { validator(value) } -> std::convertible_to<bool>;
    { validator.description() } -> std::convertible_to<std::string_view>;
};

namespace detail {

template <typename T>
std::string describeValidationValue(const T& value) {
    std::ostringstream output;
    if constexpr (std::floating_point<T>) {
        output << std::setprecision(std::numeric_limits<T>::max_digits10);
    }
    if constexpr (std::same_as<T, std::string>) {
        output << std::quoted(value);
    } else {
        output << value;
    }
    return output.str();
}

template <typename T, typename U>
bool validationLess(T value, U bound) {
    if constexpr (std::integral<T> && std::integral<U>) {
        return std::cmp_less(value, bound);
    } else {
        return static_cast<long double>(value) < static_cast<long double>(bound);
    }
}

template <typename T, typename U>
bool validationLessEqual(T value, U bound) {
    if constexpr (std::integral<T> && std::integral<U>) {
        return std::cmp_less_equal(value, bound);
    } else {
        return static_cast<long double>(value) <= static_cast<long double>(bound);
    }
}

}  // namespace detail

/** @brief Require a value strictly greater than zero. */
struct Positive {
    template <typename T>
        requires std::integral<T> || std::floating_point<T>
    [[nodiscard]] bool operator()(T value) const {
        return value > T{0};
    }

    /** @brief Describe the failed constraint. */
    [[nodiscard]] std::string_view description() const { return "must be positive"; }
};

/** @brief Require a value greater than or equal to zero. */
struct NonNegative {
    template <typename T>
        requires std::integral<T> || std::floating_point<T>
    [[nodiscard]] bool operator()(T value) const {
        return value >= T{0};
    }

    /** @brief Describe the failed constraint. */
    [[nodiscard]] std::string_view description() const { return "must be nonnegative"; }
};

/** @brief Require a value strictly below a runtime bound. */
template <typename Bound>
    requires std::integral<Bound> || std::floating_point<Bound>
struct Below {
    Bound limit;

    template <typename T>
        requires std::integral<T> || std::floating_point<T>
    [[nodiscard]] bool operator()(T value) const {
        return detail::validationLess(value, limit);
    }

    /** @brief Describe the failed constraint, including the bound. */
    [[nodiscard]] std::string description() const {
        return "must be below " + detail::describeValidationValue(limit);
    }
};

/** @brief Require a value strictly below a compile-time numeric bound. */
template <auto Limit>
    requires std::integral<decltype(Limit)> || std::floating_point<decltype(Limit)>
struct LessThan {
    template <typename T>
        requires std::integral<T> || std::floating_point<T>
    [[nodiscard]] bool operator()(T value) const {
        return Below{Limit}(value);
    }

    /** @brief Describe the failed constraint, including the bound. */
    [[nodiscard]] std::string description() const { return Below{Limit}.description(); }
};

/** @brief Require a value within an inclusive runtime interval. */
template <typename Bound>
    requires std::integral<Bound> || std::floating_point<Bound>
struct InRange {
    Bound min;
    Bound max;

    template <typename T>
        requires std::integral<T> || std::floating_point<T>
    [[nodiscard]] bool operator()(T value) const {
        return detail::validationLessEqual(min, value) && detail::validationLessEqual(value, max);
    }

    /** @brief Describe the failed constraint, including both endpoints. */
    [[nodiscard]] std::string description() const {
        auto result = std::string("must be in [");
        result += detail::describeValidationValue(min);
        result += ", ";
        result += detail::describeValidationValue(max);
        result += ']';
        return result;
    }
};

}  // namespace vde
