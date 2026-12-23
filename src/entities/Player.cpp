#include "Player.h"
#include "../graphics/Heightmap/Heightmap.h"

Player::Player(const glm::vec3 &initialPosition, Camera &camera)
    : Entity(initialPosition), playerCamera(camera) {
    updateCameraPosition();
}

void Player::toggleMovementMode() {
    if (CurrentMode == WALKING) {
        CurrentMode = FLYING;
    } else {
        CurrentMode = WALKING;
    }
    Velocity = glm::vec3(0.0f);
    MoveDirection = glm::vec3(0.0f);
}

void Player::crouch() {

}

void Player::changeMoveSpeed(float value) {
    MoveSpeed = value;
}

void Player::processMovement(Player_Movement direction) {
    glm::vec3 front = playerCamera.Front;
    glm::vec3 right = playerCamera.Right;

    if (CurrentMode == WALKING) {
        // Горизонтальное движение
        front.y = 0.0f;
        if (glm::length(front) > 0.0f) {
            front = glm::normalize(front);
        }
        right.y = 0.0f;
        if (glm::length(right) > 0.0f) {
            right = glm::normalize(right);
        }
    } else {
        // В режиме полёта — движение в направлении взгляда
        front = glm::normalize(front);
        right = glm::normalize(right);
    }

    if (direction == FORWARD) MoveDirection += front;
    if (direction == BACKWARD) MoveDirection -= front;
    if (direction == LEFT) MoveDirection -= right;
    if (direction == RIGHT) MoveDirection += right;

    if (CurrentMode == FLYING) {
        if (direction == UP) MoveDirection.y += 1.0f;
        if (direction == DOWN) MoveDirection.y -= 1.0f;
    } else {
        if (direction == JUMP && IsGrounded) {
            Velocity.y = JumpVelocity;
            IsGrounded = false;
        }
    }
}

void Player::updateWalking(float deltaTime, const HeightMap &terrain) {
    // Целевая горизонтальная скорость
    glm::vec3 targetVelocity(0.0f);

    if (glm::length(glm::vec2(MoveDirection.x, MoveDirection.z)) > 0.0f) {
        glm::vec3 normalizedDir = glm::normalize(glm::vec3(MoveDirection.x, 0.0f, MoveDirection.z));
        targetVelocity.x = normalizedDir.x * MoveSpeed;
        targetVelocity.z = normalizedDir.z * MoveSpeed;
    }

    // Плавное приближение к целевой скорости
    float factor;
    if (IsGrounded) {
        factor = 1.0f - exp(-Friction * deltaTime);
    } else {
        float airControl = 0.4f;
        factor = 1.0f - exp(-Friction * airControl * deltaTime);
    }

    Velocity.x += (targetVelocity.x - Velocity.x) * factor;
    Velocity.z += (targetVelocity.z - Velocity.z) * factor;

    // Физика с гравитацией и столкновениями
    applyPhysics(deltaTime, terrain);

    IsGrounded = (Velocity.y == 0.0f);
}

void Player::updateFlying(float deltaTime) {
    glm::vec3 targetVelocity(0.0f);

    if (glm::length(MoveDirection) > 0.0f) {
        glm::vec3 normalizedDir = glm::normalize(MoveDirection);
        targetVelocity = normalizedDir * FlySpeed;
    }

    float factor = 1.0f - exp(-Friction * deltaTime);
    Velocity += (targetVelocity - Velocity) * factor;

    // Обновляем позицию напрямую (без гравитации)
    Position += Velocity * deltaTime;
}

void Player::update(float deltaTime, const HeightMap &terrain) {
    if (CurrentMode == WALKING) {
        updateWalking(deltaTime, terrain);
    } else {
        updateFlying(deltaTime);
    }

    // Сброс направления
    MoveDirection = glm::vec3(0.0f);

    // Камера следует за игроком
    updateCameraPosition();
}
