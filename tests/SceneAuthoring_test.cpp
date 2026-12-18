/**
 * @file SceneAuthoring_test.cpp
 * @brief Construction, pooling, grouping and typed binding authoring tests.
 */

#include <vde/NumericUtils.h>
#include <vde/api/Scene.h>
#include <vde/api/SceneAuthoring.h>
#include <vde/api/SpriteGroup.h>
#include <vde/api/SpritePool.h>
#include <vde/api/StateBindings.h>
#include <vde/api/TextEntity.h>

#include <limits>
#include <stdexcept>

#include <gtest/gtest.h>

namespace vde::test {

TEST(SceneAuthoringTest, AppliesSpriteAndTextDescriptorsWithoutRendering) {
    Scene scene;
    auto sprite = createSprite(scene, {.position = {2.0f, -3.0f},
                                       .size = {0.5f, 0.75f},
                                       .color = Color::cyan(),
                                       .visible = false});
    EXPECT_FLOAT_EQ(sprite->getPosition().x, 2.0f);
    EXPECT_FLOAT_EQ(sprite->getPosition().y, -3.0f);
    EXPECT_FLOAT_EQ(sprite->getPosition().z, 0.0f);
    EXPECT_FLOAT_EQ(sprite->getScale().x, 0.5f);
    EXPECT_FLOAT_EQ(sprite->getScale().z, 1.0f);
    EXPECT_EQ(sprite->getColor(), Color::cyan());
    EXPECT_FALSE(sprite->isVisible());

    auto label = createText(scene, {.text = "SCORE",
                                    .font = &BitmapFont::large(),
                                    .style = {.color = Color::yellow(), .pixelScale = 2},
                                    .position = {4.0f, 5.0f},
                                    .anchor = {1.0f, 0.5f},
                                    .height = 0.3f,
                                    .maxWidth = 8.0f});
    EXPECT_EQ(label->getText(), "SCORE");
    EXPECT_EQ(label->getStyle().color, Color::yellow());
    EXPECT_FLOAT_EQ(label->getPosition().x, 4.0f);
    EXPECT_FLOAT_EQ(label->getWorldHeight(), 0.3f);
    EXPECT_FLOAT_EQ(label->getMaxWidth(), 8.0f);
    EXPECT_EQ(scene.getEntities().size(), 2u);
}

TEST(SceneAuthoringTest, InvalidDescriptorsDoNotAttachEntities) {
    Scene scene;
    EXPECT_THROW(createSprite(scene, {.size = {-1.0f, 1.0f}}), std::runtime_error);
    EXPECT_THROW(createSprite(scene, {.position = {std::numeric_limits<float>::infinity(), 0.0f}}),
                 std::runtime_error);
    EXPECT_THROW(createText(scene, {.text = {}, .height = -1.0f}), std::runtime_error);
    EXPECT_TRUE(scene.getEntities().empty());
}

TEST(SpritePoolTest, CapacityReuseMovementAndResetHaveOnePositionSource) {
    Scene scene;
    SpritePool pool(scene, {.size = {0.12f, 0.38f}}, 2);
    auto* first = pool.trySpawn({1.0f, 2.0f});
    auto* second = pool.trySpawn({3.0f, 4.0f});
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);
    EXPECT_EQ(pool.trySpawn({0.0f, 0.0f}), nullptr);
    first->velocity = {2.0f, -4.0f};
    pool.update(0.5f);
    EXPECT_FLOAT_EQ(first->entity->getPosition().x, 2.0f);
    EXPECT_FLOAT_EQ(first->entity->getPosition().y, 0.0f);
    EXPECT_TRUE(first->entity->isVisible());

    pool.retire(*first);
    EXPECT_FALSE(first->active);
    EXPECT_FALSE(first->entity->isVisible());
    auto* reused = pool.trySpawn({-2.0f, 1.0f});
    ASSERT_EQ(reused, first);
    EXPECT_EQ(reused->velocity, glm::vec2(0.0f));
    EXPECT_FLOAT_EQ(reused->entity->getPosition().x, -2.0f);

    pool.reset();
    for (const auto& entry : pool.entries()) {
        EXPECT_FALSE(entry.active);
        EXPECT_FALSE(entry.entity->isVisible());
    }
    EXPECT_EQ(scene.getEntities().size(), 2u);
}

TEST(SpritePoolTest, RetiresOutsideByCenterAndKeepsBoundaryTouchingShot) {
    Scene scene;
    SpritePool pool(scene, {.size = {1.0f, 1.0f}}, 2);
    auto* edge = pool.trySpawn({0.0f, 5.2f});
    auto* outside = pool.trySpawn({0.0f, 5.21f});
    ASSERT_NE(edge, nullptr);
    ASSERT_NE(outside, nullptr);
    pool.retireOutside(WorldBounds2D::fromCenterSize({0.0f, 0.0f}, {18.0f, 10.4f}));
    EXPECT_TRUE(edge->active);
    EXPECT_FALSE(outside->active);
    EXPECT_FALSE(outside->entity->isVisible());
}

TEST(SpritePoolTest, DetachesOwnedSpritesWhenDestroyed) {
    Scene scene;
    {
        SpritePool pool(scene, {}, 2);
        EXPECT_EQ(scene.getEntities().size(), 2u);
        ASSERT_NE(pool.trySpawn({0.0f, 0.0f}), nullptr);
    }
    EXPECT_TRUE(scene.getEntities().empty());
}

TEST(SpriteGroupTest, TranslatesChildrenAndPreservesChildVisibilityAcrossHideShow) {
    Scene scene;
    SpriteGroup group;
    auto body = createSprite(scene, {});
    auto cockpit = createSprite(scene, {});
    group.add(body, {0.0f, 0.0f});
    group.add(cockpit, {0.0f, 0.17f});
    group.setPosition({3.0f, -3.8f});
    EXPECT_FLOAT_EQ(body->getPosition().x, 3.0f);
    EXPECT_FLOAT_EQ(cockpit->getPosition().y, -3.63f);

    group.setChildVisible(body, false);
    group.setVisible(false);
    group.setPosition({-2.0f, 1.0f});
    group.setVisible(true);
    EXPECT_FALSE(body->isVisible());
    EXPECT_TRUE(cockpit->isVisible());
    EXPECT_FLOAT_EQ(cockpit->getPosition().x, -2.0f);
    EXPECT_FLOAT_EQ(cockpit->getPosition().y, 1.17f);
    group.setChildVisible(body, true);
    EXPECT_TRUE(body->isVisible());
    EXPECT_THROW(group.add(body, {}), std::runtime_error);
    EXPECT_THROW(group.add(nullptr, {}), std::runtime_error);
}

TEST(StateBindingsTest, ExposesLiveMembersAndRefreshesTextAfterStateAssignment) {
    struct State {
        int score = 0;
        bool won = false;
        std::string status = "Ready";
    } state;
    Scene scene;
    auto score = createText(scene, {});
    auto status = createText(scene, {});
    StateBindings bindings;
    bindings.expose("score", state, &State::score);
    bindings.expose("won", state, &State::won);
    bindings.bindText(score, state, &State::score, "SCORE  ");
    bindings.bindText(status, state, &State::status, "");
    bindings.updateText();
    EXPECT_EQ(score->getText(), "SCORE  0");
    EXPECT_EQ(status->getText(), "Ready");
    EXPECT_EQ(bindings.getValue("won"), 0.0);
    EXPECT_FALSE(bindings.getValue("unknown").has_value());

    state.score = 40;
    state.won = true;
    state.status = "Won";
    bindings.updateText();
    EXPECT_EQ(bindings.getValue("score"), 40.0);
    EXPECT_EQ(bindings.getValue("won"), 1.0);
    EXPECT_EQ(score->getText(), "SCORE  40");
    EXPECT_EQ(status->getText(), "Won");

    state = State{};
    bindings.updateText();
    EXPECT_EQ(score->getText(), "SCORE  0");
    EXPECT_EQ(status->getText(), "Ready");
    EXPECT_THROW(bindings.expose("score", state, &State::score), std::runtime_error);
}

TEST(StateBindingsTest, RejectsNonfiniteAndOutOfRangeFloatingPointMembers) {
    struct State {
        long double amount = 0.0L;
    } state;
    StateBindings bindings;
    bindings.expose("amount", state, &State::amount);

    state.amount = (std::numeric_limits<double>::max)();
    EXPECT_EQ(bindings.getValue("amount"), (std::numeric_limits<double>::max)());

    const auto expectRejected = [&](long double amount) {
        state.amount = amount;
        EXPECT_THROW(static_cast<void>(bindings.getValue("amount")), std::runtime_error);
    };
    expectRejected(std::numeric_limits<long double>::quiet_NaN());
    expectRejected(std::numeric_limits<long double>::infinity());
    expectRejected(-std::numeric_limits<long double>::infinity());
    if constexpr (std::numeric_limits<long double>::max_exponent >
                  std::numeric_limits<double>::max_exponent) {
        expectRejected((std::numeric_limits<long double>::max)());
    }
}

TEST(NumericUtilsTest, ChecksBothEndsBeforeNarrowingToFloat) {
    constexpr double limit = (std::numeric_limits<float>::max)();
    EXPECT_TRUE(isInFiniteFloatRange<float>(limit));
    EXPECT_TRUE(isInFiniteFloatRange<float>(-limit));
    EXPECT_FALSE(isInFiniteFloatRange<float>(limit * 2.0));
    EXPECT_FALSE(isInFiniteFloatRange<float>(-limit * 2.0));
}

}  // namespace vde::test
