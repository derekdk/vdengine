/**
 * @file ActionInputHandler_test.cpp
 * @brief Action routing and digital axis authoring tests.
 */

#include <vde/api/ActionInputHandler.h>

#include <stdexcept>

#include <gtest/gtest.h>

namespace vde::test {

TEST(ActionInputHandlerTest, RoutesMultipleKeysAndCancelsOpposingDirections) {
    ActionInputHandler handler;
    auto& actions = handler.actions();
    actions.bindKeys("left", {KEY_LEFT, KEY_A});
    actions.bindKeys("right", {KEY_RIGHT, KEY_D});

    handler.onKeyPress(KEY_LEFT);
    handler.onKeyPress(KEY_A);
    EXPECT_FLOAT_EQ(actions.digitalAxis("left", "right"), -1.0f);
    handler.onKeyRelease(KEY_LEFT);
    EXPECT_FLOAT_EQ(actions.digitalAxis("left", "right"), -1.0f);
    handler.onKeyPress(KEY_D);
    EXPECT_FLOAT_EQ(actions.digitalAxis("left", "right"), 0.0f);
    handler.onKeyRelease(KEY_A);
    EXPECT_FLOAT_EQ(actions.digitalAxis("left", "right"), 1.0f);
    EXPECT_THROW(static_cast<void>(actions.digitalAxis("missing", "right")), std::runtime_error);
}

TEST(ActionInputHandlerTest, ConsumesOneShotWithoutClearingHeldAndSupportsRebinding) {
    ActionInputHandler handler;
    InputHandler& input = handler;
    auto* actions = input.getActionMap();
    ASSERT_NE(actions, nullptr);
    actions->bindKeys("restart", {KEY_R});
    input.onKeyPress(KEY_R);
    input.onKeyRepeat(KEY_R);
    EXPECT_TRUE(actions->consumePressed("restart"));
    EXPECT_FALSE(actions->consumePressed("restart"));
    EXPECT_TRUE(actions->isHeld("restart"));
    input.onKeyRelease(KEY_R);
    input.onKeyPress(KEY_R);
    EXPECT_TRUE(actions->consumePressed("restart"));

    actions->bindKeys("restart", {KEY_SPACE});
    input.onKeyRelease(KEY_R);
    input.onKeyPress(KEY_R);
    EXPECT_FALSE(actions->isHeld("restart"));
    input.onKeyPress(KEY_SPACE);
    EXPECT_TRUE(actions->isHeld("restart"));
}

TEST(ActionInputHandlerTest, DisconnectReleasesOnlyThatDevicesSources) {
    ActionInputHandler handler;
    auto& actions = handler.actions();
    actions.bindKeys("fire", {KEY_SPACE});
    actions.addBinding("fire", InputActionBinding::gamepadButton(GAMEPAD_BUTTON_A));
    actions.addBinding("right", InputActionBinding::gamepadAxisPositive(GAMEPAD_AXIS_LEFT_X));
    handler.onKeyPress(KEY_SPACE);
    handler.onGamepadButtonPress(0, GAMEPAD_BUTTON_A);
    handler.onGamepadButtonPress(1, GAMEPAD_BUTTON_A);
    handler.onGamepadAxis(0, GAMEPAD_AXIS_LEFT_X, 0.9f);
    EXPECT_TRUE(actions.isHeld("right"));

    handler.onGamepadDisconnect(0);
    EXPECT_FALSE(actions.isHeld("right"));
    EXPECT_TRUE(actions.consumeReleased("right"));
    EXPECT_TRUE(actions.isHeld("fire"));
    handler.onKeyRelease(KEY_SPACE);
    EXPECT_TRUE(actions.isHeld("fire"));
    handler.onGamepadDisconnect(1);
    EXPECT_FALSE(actions.isHeld("fire"));
    EXPECT_TRUE(actions.consumeReleased("fire"));
}

}  // namespace vde::test
