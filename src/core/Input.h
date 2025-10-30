#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include "Camera.h"

class Input {
public:
    static void processInput(GLFWwindow* window, Camera& camera, float deltaTime);
};
