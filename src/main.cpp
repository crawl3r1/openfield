#include "core/Window.h"
#include "core/Input.h"
#include "core/Camera.h"
#include "graphics/Model.h"
#include "graphics/Renderer.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

int main() {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);

    // Создаём Renderer
    Renderer renderer(SCR_WIDTH, SCR_HEIGHT);

    // Настройка directional light
    renderer.dirLight.direction = glm::vec3(-0.2f, -1.0f, -0.3f);
    renderer.dirLight.ambient   = glm::vec3(0.05f);
    renderer.dirLight.diffuse   = glm::vec3(0.4f);
    renderer.dirLight.specular  = glm::vec3(0.5f);

    // Настройка point lights
    glm::vec3 pointPositions[] = {
        glm::vec3(0.7f, 0.2f, 2.0f),
        glm::vec3(2.3f, -3.3f, -4.0f),
        glm::vec3(-4.0f, 2.0f, -12.0f),
        glm::vec3(0.0f, 0.0f, -3.0f)
    };

    for (int i = 0; i < 4; ++i) {
        PointLight light;
        light.position  = pointPositions[i];
        light.constant  = 1.0f;
        light.linear    = 0.09f;
        light.quadratic = 0.032f;
        light.ambient   = glm::vec3(0.05f);
        light.diffuse   = glm::vec3(0.8f);
        light.specular  = glm::vec3(1.0f);
        renderer.pointLights.push_back(light);
    }

    // Загружаем модель
    Model ourModel("res/models/mountain_cat/mountaincat.obj");
    glm::vec3 center = ourModel.GetCenter();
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

        // Рендерим сцену с моделью
        renderer.renderScene(camera, ourModel);

        // Рендерим скайбокс
        renderer.renderSkybox(camera);

        // Обновление окна
        glfwSwapBuffers(window.getGLFWwindow());
        glfwPollEvents();
    }

    return 0;
}
