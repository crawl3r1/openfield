#include "Entity.h"
#include "../graphics/Heightmap/Heightmap.h"

Entity::Entity(const glm::vec3& initialPosition)
    : Position(initialPosition), Velocity(0.0f) {}

void Entity::applyPhysics(float deltaTime, const HeightMap& terrain) {
    // 1. Применение гравитации и обновление Position
    Velocity.y += Gravity * deltaTime;
    Position += Velocity * deltaTime;

    // 2. ОБНАРУЖЕНИЕ СТОЛКНОВЕНИЙ
    float terrainHeight = terrain.getHeightWorld(Position.x, Position.z);
    float requiredY = terrainHeight + getCollisionOffset(); // Используем геттер!

    if (Position.y < requiredY) {
        // Жесткая коррекция позиции
        Position.y = requiredY;

        // НОВОЕ ИСПРАВЛЕНИЕ: Обнуляем вертикальную скорость безусловно,
        // так как мы принудительно установили позицию на землю.
        // Это предотвращает дальнейшее падение и устраняет "тряску" на земле.
        Velocity.y = 0.0f;

        // Если вы видите, что игрок "приклеивается" к земле после прыжка,
        // это значит, что Horizontal Movement не хватает силы, чтобы преодолеть
        // трение/лимит скорости.
    }
}

void Entity::update(float deltaTime, const HeightMap& terrain) {
    applyPhysics(deltaTime, terrain);
}