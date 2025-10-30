#pragma once
#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>

class Window {
public:
    Window(int width, int height, const std::string &title);
    ~Window();

    void update();
    bool shouldClose() const;
    GLFWwindow* getGLFWwindow() const;

    static void framebuffer_size_callback(GLFWwindow* window, int width, int height);

private:
    GLFWwindow* window;
    int width, height;
    std::string title;
};
