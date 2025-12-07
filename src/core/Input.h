#pragma once
#include <GLFW/glfw3.h>

class Camera;
class Player; // Добавляем Player

class Input {
public:
    // Изменение: теперь Input обрабатывает Camera для вращения и Player для движения
    void processInput(GLFWwindow* window, Camera& camera, Player& player, float deltaTime);
};