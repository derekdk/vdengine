#pragma once

/**
 * @file GameDefinition.h
 * @brief Validated version-one JSON gameplay descriptors without a public JSON dependency.
 */

#include <vde/api/SceneAuthoring.h>
#include <vde/api/ValueValidators.h>

#include <concepts>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <variant>

namespace vde {

/** @brief Types supported by typed tuning lookups. */
template <typename T>
concept DefinitionValue = std::same_as<T, float> || std::same_as<T, double> ||
                          std::same_as<T, int> || std::same_as<T, std::string>;

/**
 * @brief Immutable-by-interface sprite/text descriptors and numeric/string tuning.
 *
 * The root has required "version": 1 and optional object maps "tuning", "sprites",
 * and "texts". Descriptor properties are optional and inherit authoring defaults.
 * Unknown fields, invalid types/constraints, and missing lookup names throw errors
 * containing the source name and field path. No assets, references, or hot reload.
 * Returned descriptor references remain valid until this definition is destroyed,
 * moved from, or assigned to.
 */
class GameDefinition {
  public:
    /** @brief Copy a definition and its descriptors. */
    GameDefinition(const GameDefinition&) = default;
    /** @brief Copy-assign a definition and its descriptors. */
    GameDefinition& operator=(const GameDefinition&) = default;
    /** @brief Move a definition; hash container movement may allocate. */
    GameDefinition(GameDefinition&&) noexcept(false) = default;
    /** @brief Move-assign a definition. */
    GameDefinition& operator=(GameDefinition&&) noexcept(false) = default;

    /**
     * @brief Parse a complete JSON definition without creating scene entities.
     * @param source JSON document.
     * @param sourceName Diagnostic source label.
     * @return Validated definition.
     * @throws std::runtime_error for malformed or invalid definitions.
     */
    [[nodiscard]] static GameDefinition parse(std::string_view source,
                                              std::string sourceName = "<memory>");
    /**
     * @brief Read and parse a JSON definition file.
     * @param path File path, also used in diagnostics.
     * @return Validated definition.
     * @throws std::runtime_error for file errors or invalid definitions.
     */
    [[nodiscard]] static GameDefinition load(const std::filesystem::path& path);
    /**
     * @brief Look up a sprite descriptor.
     * @param name Descriptor name.
     * @return Validated options.
     * @throws std::runtime_error if the name is missing.
     */
    [[nodiscard]] const SpriteOptions& sprite(std::string_view name) const;
    /**
     * @brief Look up a text descriptor.
     * @param name Descriptor name.
     * @return Validated options with a built-in singleton font.
     * @throws std::runtime_error if the name is missing.
     */
    [[nodiscard]] const TextOptions& text(std::string_view name) const;
    /**
     * @brief Read numeric tuning.
     * @param name Tuning key.
     * @return Finite numeric value.
     * @throws std::runtime_error for missing keys or nonnumeric values.
     */
    [[nodiscard]] double number(std::string_view name) const;
    /**
     * @brief Read exact integral tuning representable by int.
     * @param name Tuning key.
     * @return Integer value.
     * @throws std::runtime_error for missing, fractional, out-of-range, or nonnumeric values.
     */
    [[nodiscard]] int integer(std::string_view name) const;
    /**
     * @brief Read string tuning (also suitable for metadata).
     * @param name Tuning key.
     * @return String value.
     * @throws std::runtime_error for missing keys or nonstring values.
     */
    [[nodiscard]] std::string string(std::string_view name) const;

    /**
     * @brief Safely convert tuning and apply default-constructed validators in order.
     * @tparam T float, double, int, or std::string.
     * @tparam Validators Const-callable predicates providing description().
     * @param name Tuning key.
     * @return Converted value, unchanged by validation.
     * @throws std::runtime_error for lookup, conversion, or the first failed constraint.
     */
    template <DefinitionValue T, typename... Validators>
        requires((ValueValidator<Validators, T> && std::default_initializable<Validators>) && ...)
    [[nodiscard]] T get(std::string_view name) const {
        return getValidated<T>(name, Validators{}...);
    }

    /**
     * @brief Safely convert tuning and apply supplied validator instances in order.
     * @param name Tuning key.
     * @param validators Const-callable predicates providing description().
     * @return Converted value, unchanged by validation.
     * @throws std::runtime_error for lookup, conversion, or the first failed constraint.
     */
    template <DefinitionValue T, typename... Validators>
        requires(sizeof...(Validators) > 0 && (ValueValidator<Validators, T> && ...))
    [[nodiscard]] T get(std::string_view name, const Validators&... validators) const {
        return getValidated<T>(name, validators...);
    }

    /**
     * @brief Bind a typed validator pack to this definition for repeated key lookups.
     * @return A borrowed callable accepting a tuning key.
     * @note The definition must outlive the callable; temporaries are rejected.
     */
    template <DefinitionValue T, typename... Validators>
        requires((ValueValidator<Validators, T> && std::default_initializable<Validators>) && ...)
    [[nodiscard]] auto reader() const& {
        return [this](std::string_view name) { return get<T, Validators...>(name); };
    }

    /**
     * @brief Bind copies of runtime validators for repeated key lookups.
     * @param validators Const-callable, copyable predicates providing description().
     * @return A borrowed callable accepting a tuning key, owning its validator copies.
     * @note The definition must outlive the callable; temporaries are rejected.
     */
    template <DefinitionValue T, typename... Validators>
        requires(sizeof...(Validators) > 0 &&
                 ((ValueValidator<Validators, T> && std::copy_constructible<Validators>) && ...))
    [[nodiscard]] auto reader(const Validators&... validators) const& {
        return [this, ... checks = validators](std::string_view name) {
            return get<T>(name, checks...);
        };
    }

    template <DefinitionValue T, typename... Validators>
    [[nodiscard]] auto reader() const&& = delete;
    template <DefinitionValue T, typename... Validators>
    [[nodiscard]] auto reader(const Validators&... validators) const&& = delete;

  private:
    GameDefinition() = default;

    [[nodiscard]] float floatValue(std::string_view name) const;
    [[noreturn]] void validationError(std::string_view name, std::string_view value,
                                      std::string_view constraint) const;

    template <DefinitionValue T, typename... Validators>
    [[nodiscard]] T getValidated(std::string_view name, const Validators&... validators) const {
        const auto value = [this, name]() -> T {
            if constexpr (std::same_as<T, float>) {
                return floatValue(name);
            } else if constexpr (std::same_as<T, double>) {
                return number(name);
            } else if constexpr (std::same_as<T, int>) {
                return integer(name);
            } else {
                return string(name);
            }
        }();
        if constexpr (sizeof...(Validators) > 0) {
            const auto validate = [&](const auto& validator) {
                if (!validator(value)) {
                    validationError(name, detail::describeValidationValue(value),
                                    validator.description());
                }
            };
            (validate(validators), ...);
        }
        return value;
    }

    std::string m_sourceName;
    std::unordered_map<std::string, SpriteOptions> m_sprites;
    std::unordered_map<std::string, TextOptions> m_texts;
    std::unordered_map<std::string, std::variant<double, std::string>> m_tuning;
};

}  // namespace vde
