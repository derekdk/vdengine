#include <vde/api/Scene.h>
#include <vde/api/SceneAuthoring.h>

#include <memory>

#include "SceneAuthoringValidation.h"

namespace vde {
namespace {

template <typename T>
std::shared_ptr<T> attach(Scene& scene, std::shared_ptr<T> entity) {
    try {
        scene.addEntity(std::static_pointer_cast<Entity>(entity));
    } catch (...) {
        scene.removeEntity(entity->getId());
        throw;
    }
    return entity;
}

}  // namespace

SpriteEntity::Ref createSprite(Scene& scene, const SpriteOptions& options) {
    detail::validateSpriteOptions(options, "createSprite", "$");
    auto entity = std::make_shared<SpriteEntity>();
    entity->setPosition(options.position.x, options.position.y, 0.0f);
    entity->setScale(options.size.x, options.size.y, 1.0f);
    entity->setColor(options.color);
    entity->setVisible(options.visible);
    return attach(scene, std::move(entity));
}

TextEntity::Ref createText(Scene& scene, const TextOptions& options) {
    detail::validateTextOptions(options, "createText", "$");
    auto entity = std::make_shared<TextEntity>();
    entity->setText(options.text);
    entity->setFont(*options.font);
    entity->setStyle(options.style);
    entity->setPosition(options.position.x, options.position.y, 0.0f);
    entity->setAnchor(options.anchor.x, options.anchor.y);
    entity->setMaxWidth(options.maxWidth);
    entity->setWorldHeight(options.height);
    return attach(scene, std::move(entity));
}

}  // namespace vde
