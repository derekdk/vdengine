#include "../games/level_builder/Input.h"
#include <gtest/gtest.h>

namespace levelbuilder::test {

TEST(LevelBuilderInputTest, GenericHandlerExposesLiveModeActions) {
    LevelBuilderInput input;
    vde::InputHandler& handler = input;
    auto* actionMap = handler.getActionMap();
    ASSERT_EQ(actionMap, &input.actions());

    handler.onKeyPress(vde::KEY_A);
    ASSERT_TRUE(actionMap->isHeld("move_left"));
    handler.onKeyRelease(vde::KEY_A);
    EXPECT_FALSE(actionMap->isHeld("move_left"));
    EXPECT_TRUE(actionMap->isReleased("move_left"));

    input.setMode(LevelBuilderInputMode::DevelopmentMove);
    ASSERT_EQ(handler.getActionMap(), actionMap);
    handler.onGamepadButtonPress(0, vde::GAMEPAD_BUTTON_A);
    ASSERT_TRUE(actionMap->isHeld("add_layer"));
    handler.onGamepadButtonRelease(0, vde::GAMEPAD_BUTTON_A);
    EXPECT_FALSE(actionMap->isHeld("add_layer"));
    EXPECT_TRUE(actionMap->isReleased("add_layer"));
}

TEST(LevelBuilderInputTest, MoveModeKeepsControllerMovementAndDepthBindingsDistinct) {
    LevelBuilderInput input;
    input.setMode(LevelBuilderInputMode::DevelopmentMove);

    input.onGamepadButtonPress(0, vde::GAMEPAD_BUTTON_DPAD_LEFT);
    EXPECT_TRUE(input.actions().isPressed("move_left"));
    EXPECT_FALSE(input.actions().isPressed("layer_depth_down"));

    input.finishFrame();
    input.onGamepadAxis(0, vde::GAMEPAD_AXIS_LEFT_TRIGGER, 1.0f);
    EXPECT_TRUE(input.actions().isPressed("layer_depth_down"));
    EXPECT_FALSE(input.actions().isPressed("undo_tile_edit"));

    input.finishFrame();
    input.onGamepadAxis(0, vde::GAMEPAD_AXIS_RIGHT_X, 1.0f);
    EXPECT_TRUE(input.actions().isPressed("next_scroll_preset"));
    EXPECT_FALSE(input.actions().isPressed("move_right"));

    input.finishFrame();
    input.onGamepadAxis(0, vde::GAMEPAD_AXIS_RIGHT_X, 0.0f);
    input.onKeyPress(vde::KEY_LEFT_BRACKET);
    EXPECT_TRUE(input.actions().isPressed("previous_scroll_preset"));
}

TEST(LevelBuilderInputTest, ModeSwapReplacesKeyboardAndControllerActions) {
    LevelBuilderInput input;
    input.setMode(LevelBuilderInputMode::DevelopmentMove);

    EXPECT_TRUE(input.actions().hasAction("add_layer"));
    EXPECT_TRUE(input.actions().hasAction("layer_depth_up"));
    EXPECT_FALSE(input.actions().hasAction("paste_tile"));
    input.onKeyPress(vde::KEY_P);
    EXPECT_TRUE(input.actions().isPressed("layer_depth_up"));
    EXPECT_FALSE(input.actions().isPressed("redo_tile_edit"));

    input.setMode(LevelBuilderInputMode::DevelopmentSelectTile);

    EXPECT_FALSE(input.actions().hasAction("add_layer"));
    EXPECT_FALSE(input.actions().hasAction("layer_depth_up"));
    EXPECT_TRUE(input.actions().hasAction("paste_tile"));
    EXPECT_TRUE(input.actions().hasAction("redo_tile_edit"));
    input.onKeyPress(vde::KEY_I);
    EXPECT_TRUE(input.actions().isPressed("redo_tile_edit"));
    EXPECT_FALSE(input.actions().isPressed("layer_depth_up"));
}

TEST(LevelBuilderInputTest, ModeSwapPreservesHeldMovementWithoutSynthesizingActionEdges) {
    LevelBuilderInput input;
    input.setMode(LevelBuilderInputMode::DevelopmentMove);
    input.onGamepadButtonPress(0, vde::GAMEPAD_BUTTON_DPAD_LEFT);
    input.onGamepadAxis(0, vde::GAMEPAD_AXIS_LEFT_TRIGGER, 1.0f);

    input.setMode(LevelBuilderInputMode::DevelopmentSelectTile);

    EXPECT_TRUE(input.actions().isHeld("move_left"));
    EXPECT_FALSE(input.actions().isPressed("move_left"));
    EXPECT_TRUE(input.actions().isHeld("undo_tile_edit"));
    EXPECT_FALSE(input.actions().isPressed("undo_tile_edit"));
}

TEST(LevelBuilderInputTest, DisconnectReleasesOnlyActionsLosingTheirLastSource) {
    LevelBuilderInput input;
    auto& actions = input.actions();
    input.onGamepadButtonPress(0, vde::GAMEPAD_BUTTON_A);
    input.onGamepadAxis(0, vde::GAMEPAD_AXIS_LEFT_X, -1.0f);
    input.onGamepadButtonPress(0, vde::GAMEPAD_BUTTON_DPAD_RIGHT);
    input.finishFrame();
    input.onGamepadButtonPress(1, vde::GAMEPAD_BUTTON_DPAD_RIGHT);
    input.onKeyPress(vde::KEY_R);

    input.onGamepadDisconnect(0);

    EXPECT_FALSE(actions.isHeld("jump"));
    EXPECT_TRUE(actions.isReleased("jump"));
    EXPECT_TRUE(actions.consumeReleased("jump"));
    EXPECT_FALSE(actions.isHeld("move_left"));
    EXPECT_TRUE(actions.isReleased("move_left"));
    EXPECT_TRUE(actions.isHeld("move_right"));
    EXPECT_FALSE(actions.isReleased("move_right"));
    EXPECT_TRUE(actions.isPressed("reset"));
}

TEST(LevelBuilderInputTest, DisconnectedGamepadStateIsNotReplayedOnModeSwap) {
    LevelBuilderInput input;
    input.setMode(LevelBuilderInputMode::DevelopmentMove);
    input.onGamepadButtonPress(0, vde::GAMEPAD_BUTTON_DPAD_LEFT);
    input.onGamepadAxis(0, vde::GAMEPAD_AXIS_LEFT_TRIGGER, 1.0f);

    input.onGamepadDisconnect(0);
    input.setMode(LevelBuilderInputMode::DevelopmentSelectTile);

    EXPECT_FALSE(input.actions().isHeld("move_left"));
    EXPECT_FALSE(input.actions().isHeld("undo_tile_edit"));
}

}  // namespace levelbuilder::test