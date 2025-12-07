#pragma once
#include "Entity.h"
#include "../core/Camera.h"

enum Player_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    JUMP,
    UP,
    DOWN
};

enum MovementMode {
    WALKING,
    FLYING
};

class Player : public Entity {
public:
    Player(const glm::vec3& initialPosition, Camera& camera);

    void update(float deltaTime, const HeightMap& terrain) override;
    void processMovement(Player_Movement direction);
    void toggleMovementMode();
    MovementMode getMovementMode() const { return CurrentMode; }
    bool isFlying() const { return CurrentMode == FLYING; }
    void updateCameraPosition() { playerCamera.Position = Position; }

protected:
    Camera& playerCamera;

    const float MoveSpeed = 20.0f;
    const float FlySpeed = 100.0f;
    const float JumpVelocity = 13.0f;
    const float Friction = 12.0f;

    bool IsGrounded = true;
    MovementMode CurrentMode = WALKING;
    glm::vec3 MoveDirection = glm::vec3(0.0f);

    void updateWalking(float deltaTime, const HeightMap& terrain);
    void updateFlying(float deltaTime);
};