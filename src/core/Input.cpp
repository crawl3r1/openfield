#include "../entities/Player.h"
#include "Input.h"

void Input::processInput(GLFWwindow* window, Camera& camera, Player& player, float deltaTime) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Переключение режима по F
    static bool fKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS) {
        if (!fKeyPressed) {
            player.toggleMovementMode();
            fKeyPressed = true;
        }
    } else {
        fKeyPressed = false;
    }

    // Движение
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        player.processMovement(FORWARD);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        player.processMovement(BACKWARD);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        player.processMovement(LEFT);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        player.processMovement(RIGHT);

    // Sprinting
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        player.changeMoveSpeed(20.0f);
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_RELEASE)
        player.changeMoveSpeed(10.0f);

    // Crouching
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        player.crouch();
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_RELEASE)
        player.crouch();

    // Вертикальное движение / прыжок
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (player.isFlying()) {
            player.processMovement(UP);
        } else {
            player.processMovement(JUMP);
        }
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) {
        if (player.isFlying()) {
            player.processMovement(DOWN);
        }
    }
}