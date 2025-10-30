#pragma once
#include "Camera.h"

// Input.h
class Input {
public:
    static void processInput(GLFWwindow* window, Camera& camera, float deltaTime);
};
