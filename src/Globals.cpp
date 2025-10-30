// Globals.cpp
#include "Globals.h"
#include <glm/glm.hpp>
#include "core/Camera.h"

Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX = 1920.0f / 2.0f;
float lastY = 1200.0f / 2.0f;
bool firstMouse = true;
float deltaTime = 0.0f;
float lastFrame = 0.0f;
