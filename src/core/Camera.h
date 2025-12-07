#ifndef OPENFIELD_CAMERA_H
#define OPENFIELD_CAMERA_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum class Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT,
    BOTTOM,
    TOP
};

const float YAW = -90.0f;
const float PITCH = 0.0f;
const float SPEED = 100.0f;
const float SENSITIVITY = 0.1f;
const float ZOOM = 70.0f;

class Camera {
public:
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;

    float Yaw;
    float Pitch;
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f),
           glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f),
           float yaw = YAW,
           float pitch = PITCH)
    : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED),
      MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = position;
        WorldUp = up;
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    Camera(float posX, float posY, float posZ,
           float upX, float upY, float upZ,
           float yaw, float pitch)
    : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED),
      MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        Position = glm::vec3(posX, posY, posZ);
        WorldUp = glm::vec3(upX, upY, upZ);
        Yaw = yaw;
        Pitch = pitch;
        updateCameraVectors();
    }

    glm::mat4 GetViewMatrix(){
        return glm::lookAt(Position, Position + Front, WorldUp);
    }

    void ProcessKeyboard(Camera_Movement direction, float deltaTime){
        float velocity = MovementSpeed * deltaTime;
        if (direction == Camera_Movement::FORWARD)  Position += Front * velocity;
        if (direction == Camera_Movement::BACKWARD) Position -= Front * velocity;
        if (direction == Camera_Movement::LEFT)     Position -= Right * velocity;
        if (direction == Camera_Movement::RIGHT)    Position += Right * velocity;
        if (direction == Camera_Movement::TOP)      Position += WorldUp * velocity;
        if (direction == Camera_Movement::BOTTOM)   Position -= WorldUp * velocity;
    }

    void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true){
        yoffset *= MouseSensitivity;
        xoffset *= MouseSensitivity;

        Yaw   += xoffset;
        Pitch += yoffset;

        if (constrainPitch){
            Pitch = std::min(Pitch, 89.0f);
            Pitch = std::max(Pitch, -89.0f);
        }

        updateCameraVectors();
    }

    void ProcessMouseScroll(float yoffset){
        Zoom -= (float)yoffset;
        Zoom = std::max(Zoom, 1.0f);
        Zoom = std::min(Zoom, 70.0f);
    }

    // === ДОБАВЛЕННЫЕ ФУНКЦИИ (как в ThinMatrix) ===
    float getPitch() const { return Pitch; }
    float getYaw()   const { return Yaw; }
    glm::vec3& getPosition() { return Position; }

    void invertPitch() {
        // Мы инвертируем только угол Pitch
        Pitch = -Pitch;
        // Затем мы должны пересчитать векторы Front, Right, Up,
        // чтобы камера смотрела в правильном инвертированном направлении.
        updateCameraVectors();
    }

private:
    void updateCameraVectors(){
        glm::vec3 front;
        front.x = cos(glm::radians(Yaw)) * cos(glm::radians(Pitch));
        front.y = sin(glm::radians(Pitch));
        front.z = sin(glm::radians(Yaw)) * cos(glm::radians(Pitch));

        Front = glm::normalize(front);
        Right = glm::normalize(glm::cross(Front, WorldUp));
        Up    = glm::normalize(glm::cross(Right, Front));
    }
};

#endif //OPENFIELD_CAMERA_H
