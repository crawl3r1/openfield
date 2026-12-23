#include "Entity.h"
#include "../graphics/Heightmap/Heightmap.h"

Entity::Entity(const glm::vec3& initialPosition)
    : Position(initialPosition), Velocity(0.0f) {}

void Entity::applyPhysics(float deltaTime, const HeightMap& terrain) {
    Velocity.y += Gravity * deltaTime;
    Position += Velocity * deltaTime;

    float terrainHeight = terrain.getHeightWorld(Position.x, Position.z);
    float requiredY = terrainHeight + getCollisionOffset(); // Используем геттер!

    if (Position.y < requiredY) {
        Position.y = requiredY;

        Velocity.y = 0.0f;
    }
}

void Entity::update(float deltaTime, const HeightMap& terrain) {
    applyPhysics(deltaTime, terrain);
}