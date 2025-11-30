#include "Window.h"
#include <GL/glew.h>
#include <iostream>

Window::Window(int width, int height, const char* title)
    : window(nullptr), camera(nullptr), lastX(width/2.0f), lastY(height/2.0f), firstMouse(true)
{
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        exit(-1);
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        exit(-1);
    }

    glfwMakeContextCurrent(window);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    lastFrameTime = glfwGetTime();

    glfwSetWindowUserPointer(window, this);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "GLEW initialization failed\n";
        glfwTerminate();
        exit(-1);
    }

    glEnable(GL_DEPTH_TEST);
}

Window::~Window() {
    glfwDestroyWindow(window);
    glfwTerminate();
}

void Window::updateDisplay() {
    // 1. Обновление (свопинг) буферов
    glfwSwapBuffers(window);

    // 2. Опрос событий (необходимо для работы GLFW)
    glfwPollEvents();

    // 3. Расчет дельты времени (самое важное)
    double currentFrameTime = glfwGetTime();
    // Разница между текущим и предыдущим временем (уже в секундах)
    delta = static_cast<float>(currentFrameTime - lastFrameTime);
    lastFrameTime = currentFrameTime;
}

float Window::getFrameTimeSeconds() const {
    return delta;
}

void Window::framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void Window::mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    Window* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (!win || !win->camera) return;

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (win->firstMouse) {
        win->lastX = xpos;
        win->lastY = ypos;
        win->firstMouse = false;
    }

    float xoffset = xpos - win->lastX;
    float yoffset = win->lastY - ypos;

    win->lastX = xpos;
    win->lastY = ypos;

    win->camera->ProcessMouseMovement(xoffset, yoffset);
}

void Window::scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    Window* win = static_cast<Window*>(glfwGetWindowUserPointer(window));
    if (!win || !win->camera) return;

    win->camera->ProcessMouseScroll(static_cast<float>(yoffset));
}
