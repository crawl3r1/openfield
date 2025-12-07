#pragma once
#include <glm/glm.hpp>
#include <algorithm> // Для std::clamp

class HeightMap;

class Entity {
public:
    Entity(const glm::vec3& initialPosition);

    virtual void update(float deltaTime, const HeightMap& terrain);

    const glm::vec3& getPosition() const { return Position; }
    glm::vec3& getPosition() { return Position; } // Не-константный геттер
    const glm::vec3& getVelocity() const { return Velocity; }
    float getCollisionOffset() const { return CollisionOffset; }


protected:
    glm::vec3 Position;
    glm::vec3 Velocity;

    const float Gravity = -40.0f;
    const float CollisionOffset = 4.0f;

    void applyPhysics(float deltaTime, const HeightMap& terrain);
};