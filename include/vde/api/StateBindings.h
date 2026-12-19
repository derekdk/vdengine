#pragma once

/**
 * @file StateBindings.h
 * @brief Reference-based gameplay state exposure and weak-target text bindings.
 */

#include <vde/NumericUtils.h>
#include <vde/api/TextEntity.h>

#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace vde {

/**
 * @brief Exposes arithmetic members and updates labels from arithmetic/string members.
 *
 * State owners must outlive the bindings; no copy of gameplay state is stored.
 * Text targets are weakly referenced and expired targets are ignored.
 * Keys use ASCII [a-z_][a-z0-9_]*, and invalid/duplicate keys throw.
 * Arithmetic text uses std::to_string (bool becomes "0"/"1"); strings are appended verbatim.
 *
 * Initialize bound members before they are read.
 */
class StateBindings {
  public:
    /** @brief Create empty state and text bindings. */
    StateBindings() = default;
    StateBindings(const StateBindings&) = delete;
    StateBindings& operator=(const StateBindings&) = delete;
    StateBindings(StateBindings&&) = delete;
    StateBindings& operator=(StateBindings&&) = delete;

    /**
     * @brief Expose a live arithmetic member under a lowercase key.
     * @param name Unique key.
     * @param state State owner (must outlive this object).
     * @param member Non-null arithmetic member pointer, read only by getValue(); bool converts
     * to 0 or 1.
     * @throws std::runtime_error for invalid/duplicate keys or a null member pointer.
     */
    template <typename State, typename Member>
        requires std::is_arithmetic_v<Member>
    void expose(std::string name, State& state, Member std::remove_cv_t<State>::* member) {
        validateKey(name);
        if (member == nullptr) {
            throw std::runtime_error("StateBindings: null member pointer");
        }
        if (m_values.contains(name)) {
            throw std::runtime_error("StateBindings: duplicate key '" + name + "'");
        }
        m_values.emplace(std::move(name),
                         [&state, member]() { return toExposedValue(state.*member); });
    }

    /**
     * @brief Bind a text target to prefix + the current member value.
     * @param target Non-null text entity, held weakly.
     * @param state State owner (must outlive this object).
     * @param member Non-null arithmetic or std::string member pointer.
     * @param prefix Literal text prepended to the value; no formatting DSL.
     * @throws std::runtime_error for a null target or member pointer.
     */
    template <typename State, typename Member>
        requires(std::is_arithmetic_v<Member> || std::is_same_v<Member, std::string>)
    void bindText(const TextEntity::Ref& target, State& state,
                  Member std::remove_cv_t<State>::* member, std::string prefix = {}) {
        if (!target || member == nullptr) {
            throw std::runtime_error("StateBindings: null text target or member pointer");
        }
        m_texts.push_back({target,
                           [&state, member, prefix = std::move(prefix)]() {
                               if constexpr (std::is_same_v<Member, std::string>) {
                                   return prefix + state.*member;
                               } else {
                                   return prefix + std::to_string(state.*member);
                               }
                           },
                           std::nullopt});
    }

    /**
     * @brief Update live targets only when the resulting string changes since the last update.
     * Expired targets do not read their state owner.
     */
    void updateText() {
        for (auto& binding : m_texts) {
            if (auto target = binding.target.lock()) {
                auto text = binding.value();
                if (!binding.lastText || *binding.lastText != text) {
                    target->setText(text);
                    binding.lastText = std::move(text);
                }
            }
        }
    }

    /**
     * @brief Read a live arithmetic value.
     * @param key Lowercase state key.
     * @return Numeric value, or std::nullopt for an unregistered key.
     * @throws std::runtime_error for an invalid key or a nonfinite or out-of-range value.
     */
    [[nodiscard]] std::optional<double> getValue(std::string_view key) const {
        validateKey(key);
        const auto found = m_values.find(std::string(key));
        return found == m_values.end() ? std::nullopt : std::optional<double>(found->second());
    }

  private:
    template <typename Value>
    static double toExposedValue(Value value) {
        if constexpr (std::is_floating_point_v<Value>) {
            if (!isInFiniteFloatRange<double>(value)) {
                throw std::runtime_error(
                    "StateBindings: exposed value must be finite and within double range");
            }
        }
        return static_cast<double>(value);
    }

    static void validateKey(std::string_view key) {
        const auto letter = [](char c) { return c >= 'a' && c <= 'z'; };
        if (key.empty() || (!letter(key.front()) && key.front() != '_')) {
            throw std::runtime_error("StateBindings: invalid lowercase key '" + std::string(key) +
                                     "'");
        }
        for (char c : key) {
            if (!letter(c) && (c < '0' || c > '9') && c != '_') {
                throw std::runtime_error("StateBindings: invalid lowercase key '" +
                                         std::string(key) + "'");
            }
        }
    }

    struct TextBinding {
        std::weak_ptr<TextEntity> target;
        std::function<std::string()> value;
        std::optional<std::string> lastText;
    };
    std::unordered_map<std::string, std::function<double()>> m_values;
    std::vector<TextBinding> m_texts;
};

}  // namespace vde
