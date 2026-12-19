#pragma once

/**
 * @file SpritePool.h
 * @brief Fixed-capacity reuse of scene-owned sprites with stable entry handles.
 */

#include <vde/api/SceneAuthoring.h>
#include <vde/api/WorldBounds.h>

#include <cstddef>
#include <span>
#include <vector>

namespace vde {

/**
 * @brief Owns a fixed collection of reusable sprites; the scene must outlive the pool.
 *
 * All entries start inactive and hidden, regardless of SpriteOptions::visible.
 * Destruction removes the pool's sprites from the scene. Entry pointers remain stable
 * until destruction. Position is stored only in the sprite; movement preserves Z.
 * Callers may edit velocity and entity properties, but must not replace entity references
 * or change active/visibility directly; use trySpawn(), retire(), and reset().
 */
class SpritePool {
  public:
    /** @brief A reusable sprite and its gameplay movement/lifecycle state. */
    struct Entry {
        SpriteEntity::Ref entity;  ///< Stable, non-null sprite reference.
        glm::vec2 velocity{0.0f};  ///< World units per second.
        bool active = false;       ///< Managed by the pool.
    };

    /**
     * @brief Create capacity hidden sprites, rolling back attachments on failure.
     * @param scene Owning scene, which must outlive this pool.
     * @param options Common initial sprite properties.
     * @param capacity Maximum number of simultaneous active sprites; zero is allowed.
     * @throws std::runtime_error for invalid options.
     */
    SpritePool(Scene& scene, const SpriteOptions& options, size_t capacity);
    /** @brief Remove the pool's sprites from its scene. */
    ~SpritePool();
    SpritePool(const SpritePool&) = delete;
    SpritePool& operator=(const SpritePool&) = delete;
    SpritePool(SpritePool&&) = delete;
    SpritePool& operator=(SpritePool&&) = delete;

    /**
     * @brief Activate the first available entry, show it, and clear its velocity.
     * @param position Finite world XY spawn position.
     * @return Stable entry pointer, or nullptr when full.
     * @throws std::runtime_error for a nonfinite position or invalid entry reference.
     */
    [[nodiscard]] Entry* trySpawn(glm::vec2 position);
    /**
     * @brief Hide and deactivate an entry, clearing its velocity (idempotent).
     * @param entry Entry belonging to this pool.
     * @throws std::runtime_error if the entry does not belong to this pool.
     */
    void retire(Entry& entry);
    /** @brief Hide/deactivate every entry and clear velocities. */
    void reset();
    /** @brief Get fixed-size mutable entries without allowing container reallocation. */
    [[nodiscard]] std::span<Entry> entries() { return m_entries; }
    /** @brief Get read-only entries. */
    [[nodiscard]] std::span<const Entry> entries() const { return m_entries; }
    /**
     * @brief Move active sprites from their current entity positions.
     * @param dt Finite, nonnegative elapsed seconds.
     * @throws std::runtime_error for invalid dt, velocity, or resulting position.
     */
    void update(float dt);
    /**
     * @brief Retire active sprites whose centers lie strictly outside inclusive bounds.
     * @param bounds Finite, ordered XY bounds; sprite extents are deliberately ignored.
     * @throws std::runtime_error for invalid bounds or active entry positions.
     */
    void retireOutside(const WorldBounds2D& bounds);

  private:
    Scene& m_scene;
    std::vector<Entry> m_entries;
};

}  // namespace vde
