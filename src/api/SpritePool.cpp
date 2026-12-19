#include <vde/api/Scene.h>
#include <vde/api/SpritePool.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "SceneAuthoringValidation.h"

namespace vde {
namespace {

SpriteEntity& checkedEntity(const SpritePool::Entry& entry) {
    if (!entry.entity) {
        throw std::runtime_error("SpritePool: entry entity must not be null");
    }
    return *entry.entity;
}

glm::vec2 nextPosition(const SpritePool::Entry& entry, float dt) {
    const auto& position = checkedEntity(entry).getPosition();
    detail::validateVector(entry.velocity, "SpritePool", "$.velocity");
    const glm::vec2 next = glm::vec2(position.x, position.y) + entry.velocity * dt;
    detail::validateVector(next, "SpritePool", "$.position");
    return next;
}

void deactivate(SpritePool::Entry& entry) {
    checkedEntity(entry).setVisible(false);
    entry.active = false;
    entry.velocity = glm::vec2(0.0f);
}

}  // namespace

SpritePool::SpritePool(Scene& scene, const SpriteOptions& options, size_t capacity)
    : m_scene(scene) {
    detail::validateSpriteOptions(options, "SpritePool", "$");
    m_entries.resize(capacity);
    auto hiddenOptions = options;
    hiddenOptions.visible = false;
    try {
        for (auto& entry : m_entries) {
            entry.entity = createSprite(scene, hiddenOptions);
        }
    } catch (...) {
        for (const auto& entry : m_entries) {
            if (entry.entity) {
                scene.removeEntity(entry.entity->getId());
            }
        }
        throw;
    }
}

SpritePool::~SpritePool() {
    for (const auto& entry : m_entries) {
        if (entry.entity) {
            m_scene.removeEntity(entry.entity->getId());
        }
    }
}

SpritePool::Entry* SpritePool::trySpawn(glm::vec2 position) {
    detail::validateVector(position, "SpritePool", "$.position");
    for (auto& entry : m_entries) {
        if (!entry.active) {
            auto& entity = checkedEntity(entry);
            entity.setPosition(position.x, position.y, entity.getPosition().z);
            entry.velocity = glm::vec2(0.0f);
            entry.active = true;
            entity.setVisible(true);
            return &entry;
        }
    }
    return nullptr;
}

void SpritePool::retire(Entry& entry) {
    const auto found = std::ranges::find_if(
        m_entries, [&entry](const Entry& candidate) { return &candidate == &entry; });
    if (found == m_entries.end()) {
        throw std::runtime_error("SpritePool: cannot retire an entry from another pool");
    }
    deactivate(entry);
}

void SpritePool::reset() {
    for (const auto& entry : m_entries) {
        checkedEntity(entry);
    }
    for (auto& entry : m_entries) {
        deactivate(entry);
    }
}

void SpritePool::update(float dt) {
    if (!std::isfinite(dt) || dt < 0.0f) {
        throw std::runtime_error("SpritePool: dt must be finite and nonnegative");
    }
    for (const auto& entry : m_entries) {
        if (entry.active) {
            nextPosition(entry, dt);
        }
    }
    for (auto& entry : m_entries) {
        if (entry.active) {
            const auto position = nextPosition(entry, dt);
            entry.entity->setPosition(position.x, position.y, entry.entity->getPosition().z);
        }
    }
}

void SpritePool::retireOutside(const WorldBounds2D& bounds) {
    detail::validateVector({bounds.minX.value, bounds.minY.value}, "SpritePool", "$.bounds.min");
    detail::validateVector({bounds.maxX.value, bounds.maxY.value}, "SpritePool", "$.bounds.max");
    if (bounds.minX > bounds.maxX || bounds.minY > bounds.maxY) {
        throw std::runtime_error("SpritePool: bounds must have ordered minimum and maximum");
    }
    for (const auto& entry : m_entries) {
        if (entry.active) {
            const auto& position = checkedEntity(entry).getPosition();
            detail::validateVector({position.x, position.y}, "SpritePool", "$.position");
        }
    }
    for (auto& entry : m_entries) {
        if (entry.active) {
            const auto& position = entry.entity->getPosition();
            if (!bounds.contains(glm::vec2(position.x, position.y))) {
                deactivate(entry);
            }
        }
    }
}

}  // namespace vde
