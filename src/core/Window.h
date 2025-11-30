#pragma once
#include "GL/glew.h"
#include <GLFW/glfw3.h>
#include "Camera.h"

class Window {
public:
    Window(int width, int height, const char* title);
    ~Window();

    GLFWwindow* getGLFWwindow() const { return window; }
    void setCamera(Camera* cam) { camera = cam; }
    float getFrameTimeSeconds() const;
    void updateDisplay();

private:
    GLFWwindow* window;
    Camera* camera;

    double lastFrameTime;               // Время последнего кадра
    float delta;                        // Дельта времени в секундах

    static void framebuffer_size_callback(GLFWwindow* window, int width, int height);
    static void mouse_callback(GLFWwindow* window, double xpos, double ypos);
    static void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

    float lastX;
    float lastY;
    bool firstMouse;
};
