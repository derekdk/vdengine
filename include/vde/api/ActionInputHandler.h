#pragma once

/**
 * @file ActionInputHandler.h
 * @brief Input handler that routes keyboard and gamepad events to named actions.
 */

#include <vde/api/InputActionMap.h>
#include <vde/api/InputHandler.h>

namespace vde {

/**
 * @brief Owns an action map and forwards physical input, including scripted input.
 *
 * Consume pressed/released flags for one-shot actions, or call advanceFrame()
 * on the map after each frame's queries. Overrides should call these base
 * callbacks to retain routing. The map lives as long as the handler.
 */
class ActionInputHandler : public InputHandler {
  public:
    /** @brief Get the handler-owned named action map. */
    InputActionMap* getActionMap() override { return &m_actions; }

    /** @brief Access action bindings and state. */
    [[nodiscard]] InputActionMap& actions() { return m_actions; }
    /** @brief Access action bindings and state without mutation. */
    [[nodiscard]] const InputActionMap& actions() const { return m_actions; }

    void onKeyPress(int key) override { m_actions.handleKeyPress(key); }
    void onKeyRelease(int key) override { m_actions.handleKeyRelease(key); }
    void onGamepadButtonPress(int gamepadId, int button) override {
        m_actions.handleGamepadButtonPress(gamepadId, button);
    }
    void onGamepadButtonRelease(int gamepadId, int button) override {
        m_actions.handleGamepadButtonRelease(gamepadId, button);
    }
    void onGamepadAxis(int gamepadId, int axis, float value) override {
        m_actions.handleGamepadAxis(gamepadId, axis, value);
    }
    void onGamepadDisconnect(int gamepadId) override {
        m_actions.handleGamepadDisconnect(gamepadId);
    }

  private:
    InputActionMap m_actions;
};

}  // namespace vde
