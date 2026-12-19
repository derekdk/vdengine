#pragma once

/**
 * @file SpriteGroup.h
 * @brief Explicit translation and visibility grouping, independent of the scene graph.
 */

#include <vde/api/Entity.h>

#include <glm/glm.hpp>

#include <vector>

namespace vde {

/**
 * @brief Strongly references sprites and applies only XY translation and visibility.
 *
 * Does not attach/detach entities, rotate, scale, or automatically update a scene.
 * Child Z, scale, and rotation remain unchanged. Visibility is group visibility AND
 * stored child visibility; use setChildVisible() rather than directly hiding children.
 */
class SpriteGroup {
  public:
    /** @brief Create an empty, visible group at the origin. */
    SpriteGroup() = default;
    SpriteGroup(const SpriteGroup&) = delete;
    SpriteGroup& operator=(const SpriteGroup&) = delete;
    SpriteGroup(SpriteGroup&&) = delete;
    SpriteGroup& operator=(SpriteGroup&&) = delete;

    /**
     * @brief Add a child and immediately apply group translation/visibility.
     * @param entity Non-null sprite, not already in this group.
     * @param localPosition Finite XY offset relative to the group position.
     * @throws std::runtime_error for null/duplicate children or nonfinite positions.
     */
    void add(SpriteEntity::Ref entity, glm::vec2 localPosition);
    /**
     * @brief Position every child at position + its stored local offset.
     * @param position Finite world XY group position.
     * @throws std::runtime_error for nonfinite position or resulting child positions.
     */
    void setPosition(glm::vec2 position);
    /** @brief Get the world XY group position. */
    [[nodiscard]] glm::vec2 getPosition() const { return m_position; }
    /**
     * @brief Show/hide the group while preserving each child's local visibility.
     * @param visible Group visibility.
     */
    void setVisible(bool visible);
    /**
     * @brief Change a child's persistent local visibility, including while the group is hidden.
     * @param entity Child already registered in this group.
     * @param visible Child visibility when the group is visible.
     * @throws std::runtime_error for an unknown or null child.
     */
    void setChildVisible(SpriteEntity::Ref entity, bool visible);

  private:
    struct Child {
        SpriteEntity::Ref entity;
        glm::vec2 localPosition;
        bool visible;
    };
    glm::vec2 m_position{0.0f};
    bool m_visible = true;
    std::vector<Child> m_children;
};

}  // namespace vde
