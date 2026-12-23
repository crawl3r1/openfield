#pragma once
#include <GLFW/glfw3.h>

class Camera;
class Player;

class Input {
public:
    void processInput(GLFWwindow* window, Camera& camera, Player& player, float deltaTime);
};