#pragma once

/**
 * @file SceneAuthoring.h
 * @brief Validated, declarative creation of untextured sprites and bitmap text.
 */

#include <vde/api/Entity.h>
#include <vde/api/TextEntity.h>

#include <glm/glm.hpp>

#include <string>

namespace vde {

class Scene;

/** @brief Initial properties of an untextured, centered sprite in the XY plane. */
struct SpriteOptions {
    glm::vec2 position{0.0f};  ///< World position (Z is zero).
    glm::vec2 size{1.0f};      ///< Positive world width and height.
    Color color{};             ///< Normalized RGBA tint.
    bool visible = true;       ///< Initial visibility.
};

/** @brief Initial properties of a lazily rebuilt bitmap text entity. */
struct TextOptions {
    std::string text;                               ///< Initial text content.
    const BitmapFont* font = &BitmapFont::small();  ///< Must outlive the text entity.
    TextStyle style{};             ///< Normalized color, positive scale, nonnegative spacing.
    glm::vec2 position{0.0f};      ///< World position (Z is zero).
    glm::vec2 anchor{0.5f, 0.5f};  ///< Anchor components in [0, 1].
    float height = 0.0f;           ///< World height; zero disables auto-sizing.
    float maxWidth = 0.0f;         ///< Width limit; zero disables the limit.
};

/**
 * @brief Validate and configure a sprite before attaching it to a scene.
 * @param scene Scene that will own the entity.
 * @param options Finite position, positive finite size, and normalized finite color.
 * @return The attached sprite.
 * @throws std::runtime_error for invalid options; invalid input leaves the scene unchanged.
 */
SpriteEntity::Ref createSprite(Scene& scene, const SpriteOptions& options);

/**
 * @brief Validate and configure text before attaching it; texture rebuilding remains lazy.
 * @param scene Scene that will own the entity.
 * @param options Finite position/anchor and nonnegative finite height/maxWidth.
 * A positive maxWidth requires a positive height. Font must not be null.
 * @return The attached text entity.
 * @throws std::runtime_error for invalid options; invalid input leaves the scene unchanged.
 */
TextEntity::Ref createText(Scene& scene, const TextOptions& options);

}  // namespace vde
