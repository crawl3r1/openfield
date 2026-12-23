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
    RUNNING,
    FLYING
};

class Player : public Entity {
public:
    Player(const glm::vec3& initialPosition, Camera& camera);

    void update(float deltaTime, const HeightMap& terrain) override;
    void processMovement(Player_Movement direction);
    void toggleMovementMode();
    void crouch();
    void changeMoveSpeed(float value);
    MovementMode getMovementMode() const { return CurrentMode; }
    bool isFlying() const { return CurrentMode == FLYING; }
    void updateCameraPosition() { playerCamera.Position = Position; }

protected:
    Camera& playerCamera;

    float MoveSpeed = 10.0f;
    const float FlySpeed = 20.0f;
    const float JumpVelocity = 18.0f;
    const float Friction = 12.0f;

    bool IsGrounded = true;
    MovementMode CurrentMode = WALKING;
    glm::vec3 MoveDirection = glm::vec3(0.0f);

    void updateWalking(float deltaTime, const HeightMap& terrain);
    void updateFlying(float deltaTime);
};