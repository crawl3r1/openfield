#include "core/Window.h"
#include "core/Input.h"
#include "core/Camera.h"
#include "graphics/Model.h"
#include "graphics/Renderer.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

#include "graphics/Heightmap.h"
#include "graphics/Water.h"
#include "graphics/Water/headers/WaterFrameBuffers.h"
#include "graphics/Water/headers/WaterRenderer.h"
#include "graphics/Water/headers/WaterShader.h"
#include "graphics/Water/toolbox/GuiTexture.h"

#include <vector> // Добавлен, так как используется vector<WaterTile>

int main() {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    // Инициализация Камеры и Окна
    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);

    // Инициализация Рендерера
    Renderer renderer(SCR_WIDTH, SCR_HEIGHT);

    // Настройка Света
    renderer.dirLight.direction = glm::vec3(-0.2f, -1.0f, -0.3f);
    renderer.dirLight.ambient = glm::vec3(0.05f);
    renderer.dirLight.diffuse = glm::vec3(0.4f);
    renderer.dirLight.specular = glm::vec3(0.5f);

    glm::vec3 pointPositions[] = {
        glm::vec3(0.7f, 0.2f, 2.0f),
        glm::vec3(2.3f, -3.3f, -4.0f),
        glm::vec3(-4.0f, 2.0f, -12.0f),
        glm::vec3(0.0f, 0.0f, -3.0f)
    };

    for (int i = 0; i < 4; ++i) {
        PointLight light;
        light.position = pointPositions[i];
        light.constant = 1.0f;
        light.linear = 0.09f;
        light.quadratic = 0.032f;
        light.ambient = glm::vec3(0.05f);
        light.diffuse = glm::vec3(0.8f);
        light.specular = glm::vec3(1.0f);
        renderer.pointLights.push_back(light);
    }

    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    // Шейдеры
    Shader pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag", ShaderType::PBR);

    renderer.initIBL("res/textures/HDR/hillside.hdr");

    // Карта Высот (Террейн)
    HeightMap terrain(
        "res/textures/terrain/iceland_heightmap.png",
        renderer.heightMapShader,
        "res/textures/PBR/aerial_grass/albedo.png",
        "res/textures/PBR/aerial_grass/normal.png",
        "res/textures/PBR/aerial_grass/arm.png"
    );

    // Начальная Позиция Камеры
    camera.Position = glm::vec3(0.0f, 25.0f, 3.0f);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;


    // === ВОДА И FBO ===
    // ❗ ИСПРАВЛЕНИЕ: Переменная projection объявлена здесь, до WaterRenderer
    glm::mat4 projection = glm::perspective(
        glm::radians(camera.Zoom),
        (float) SCR_WIDTH / (float) SCR_HEIGHT,
        0.1f,
        1000.0f
    );

    const float WATER_HEIGHT = 10.0f;

    Loader loader;
    WaterFrameBuffers fbos;
    WaterShader waterShader;
    // Теперь projection доступна
    WaterRenderer waterRenderer(loader, &waterShader, projection, &fbos);
    std::vector<WaterTile> waters;
    waters.emplace_back(75.0f, 75.0f, WATER_HEIGHT);

    glEnable(GL_CLIP_DISTANCE0); // Активируем отсечение

    // Главный Цикл Рендеринга
    while (!glfwWindowShouldClose(window.getGLFWwindow())) {
        window.updateDisplay();
        deltaTime = window.getFrameTimeSeconds();
        // float currentFrame = static_cast<float>(glfwGetTime());
        // deltaTime = currentFrame - lastFrame;
        // lastFrame = currentFrame;

        Input::processInput(window.getGLFWwindow(), camera, deltaTime);

        // --- ПЛОСКОСТИ ОТСЕЧЕНИЯ ---
        glm::vec4 neutralClipPlane(0.0f, 0.0f, 0.0f, 10000.0f);
        glm::vec4 reflectionClipPlane(0.0f, 1.0f, 0.0f, -WATER_HEIGHT + 0.5f);
        glm::vec4 refractionClipPlane(0.0f, -1.0f, 0.0f, WATER_HEIGHT + 0.5f);

        // ===============================================
        // 1. ПРОХОД ОТРАЖЕНИЯ (Reflection Pass)
        // ===============================================
        fbos.bindReflectionFrameBuffer();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // --- A. Инверсия Камеры ---
        float distance = 2.0f * (camera.getPosition().y - WATER_HEIGHT);
        camera.getPosition().y -= distance;
        camera.invertPitch();

        // --- B. Установка Плоскости для отражения ---
        renderer.heightMapShader.use();
        renderer.heightMapShader.setVec4("plane", reflectionClipPlane);

        renderer.renderTerrain(terrain, camera, renderer.heightMapShader);
        renderer.renderSkybox(camera);

        // --- C. Возвращение Камеры на место ---
        camera.getPosition().y += distance;
        camera.invertPitch();
        fbos.unbindCurrentFrameBuffer(SCR_WIDTH, SCR_HEIGHT);


        // ===============================================
        // 2. ПРОХОД ПРЕЛОМЛЕНИЯ (Refraction Pass)
        // ===============================================
        fbos.bindRefractionFrameBuffer();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // --- A. Установка Плоскости для преломления ---
        renderer.heightMapShader.use();
        renderer.heightMapShader.setVec4("plane", refractionClipPlane);

        renderer.renderTerrain(terrain, camera, renderer.heightMapShader);

        fbos.unbindCurrentFrameBuffer(SCR_WIDTH, SCR_HEIGHT);


        // ===============================================
        // 3. ОСНОВНОЙ ПРОХОД (Main Pass)
        // ===============================================

        // Очистка основного буфера
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // --- A. Отключение Отсечения ---
        renderer.heightMapShader.use();
        renderer.heightMapShader.setVec4("plane", neutralClipPlane);

        // Рендеринг всей сцены
        renderer.renderTerrain(terrain, camera, renderer.heightMapShader);
        renderer.renderScene(camera);
        renderer.renderSkybox(camera);


        // ===============================================
        // 4. РЕНДЕРИНГ ВОДЫ (Water Pass)
        // ===============================================

        glm::vec3 sunPos(1000.0f, 1000.0f, -1000.0f);
        glm::vec3 sunColor(1.3f, 1.3f, 1.3f); // В PBR цвет может быть ярче 1.0
        Light sun(sunPos, sunColor);
        waterRenderer.render(waters, camera, deltaTime, &sun);



        // // Swap buffers and poll events
        // glfwSwapBuffers(window.getGLFWwindow());
        // glfwPollEvents();
    }

    glDisable(GL_CLIP_DISTANCE0);
    return 0;
}