#include "core/Window.h"
#include "core/Input.h"
#include "core/Camera.h"
#include "graphics/Model.h"
#include "graphics/Renderer.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

int main() {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    // Камера и окно
    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);

    // Renderer
    Renderer renderer(SCR_WIDTH, SCR_HEIGHT);

    // Модели
    Model mountainCat("res/models/mountain_cat/mountaincat.obj");
    renderer.addModel(&mountainCat);

    // Центрируем камеру на модели
    glm::vec3 center = mountainCat.GetCenter();
    camera.Position = center + glm::vec3(0.0f, 2.0f, 3.0f);
    camera.Front = glm::normalize(center - camera.Position);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    // Главный рендер-цикл
    while (!glfwWindowShouldClose(window.getGLFWwindow())) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        Input::processInput(window.getGLFWwindow(), camera, deltaTime);

        // Очистка буфера
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Рендерим сцену (все модели)
        renderer.renderScene(camera);

        // Рендерим скайбокс
        renderer.renderSkybox(camera);

        // Обновление окна
        glfwSwapBuffers(window.getGLFWwindow());
        glfwPollEvents();
    }

    return 0;
}
