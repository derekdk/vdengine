#include <vde/api/SpriteGroup.h>

#include <algorithm>
#include <stdexcept>
#include <utility>

#include "SceneAuthoringValidation.h"

namespace vde {

void SpriteGroup::add(SpriteEntity::Ref entity, glm::vec2 localPosition) {
    if (!entity) {
        throw std::runtime_error("SpriteGroup: child must not be null");
    }
    if (std::ranges::any_of(m_children,
                            [&entity](const Child& child) { return child.entity == entity; })) {
        throw std::runtime_error("SpriteGroup: duplicate child");
    }
    detail::validateVector(localPosition, "SpriteGroup", "$.localPosition");
    const auto position = m_position + localPosition;
    detail::validateVector(position, "SpriteGroup", "$.position");
    const bool childVisible = entity->isVisible();
    m_children.push_back({entity, localPosition, childVisible});
    entity->setPosition(position.x, position.y, entity->getPosition().z);
    entity->setVisible(m_visible && childVisible);
}

void SpriteGroup::setPosition(glm::vec2 position) {
    detail::validateVector(position, "SpriteGroup", "$.position");
    for (const auto& child : m_children) {
        detail::validateVector(position + child.localPosition, "SpriteGroup", "$.child.position");
    }
    m_position = position;
    for (const auto& child : m_children) {
        const auto worldPosition = position + child.localPosition;
        child.entity->setPosition(worldPosition.x, worldPosition.y, child.entity->getPosition().z);
    }
}

void SpriteGroup::setVisible(bool visible) {
    m_visible = visible;
    for (const auto& child : m_children) {
        child.entity->setVisible(m_visible && child.visible);
    }
}

void SpriteGroup::setChildVisible(SpriteEntity::Ref entity, bool visible) {
    const auto found = std::ranges::find_if(
        m_children, [&entity](const Child& child) { return child.entity == entity; });
    if (!entity || found == m_children.end()) {
        throw std::runtime_error("SpriteGroup: unknown child");
    }
    found->visible = visible;
    found->entity->setVisible(m_visible && visible);
}

}  // namespace vde
