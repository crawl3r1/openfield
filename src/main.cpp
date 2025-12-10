#include "core/Window.h"
#include "core/Input.h"
#include "core/Camera.h"
#include "graphics/Model/Model.h"
#include "graphics/Renderer/Renderer.h"
#include "graphics/Heightmap/Heightmap.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <vector>

#include "entities/Player.h"
#include "graphics/foliage/TreeInstancing.h"
#include "graphics/grass/GrassRenderer.h"

int main() {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    // Camera and Window
    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);
    Input inputHandler;

    // Renderer
    Renderer renderer(SCR_WIDTH, SCR_HEIGHT);

    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    // Шейдеры
    Shader pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag", ShaderType::PBR);
    renderer.initIBL("res/textures/HDR/puresky.hdr");

    // Карта Высот (Террейн)
    // HeightMap terrain(
    //     "res/textures/terrain/iceland_heightmap.png",
    //     renderer.heightMapShader,
    //     "res/textures/PBR/aerial_grass",
    //     "res/textures/PBR/rocks"
    // );
    HeightMap terrain
    (
        "",
        renderer.heightMapShader,
        "res/textures/PBR/grass_test",
        "res/textures/PBR/snow",
        true,
        2048,
        1428,
        1.0f
    );

    Model treeModel("res/textures/tree/tree.obj");
    Shader treeShader("res/shaders/tree.vert", "res/shaders/tree.frag");
    TreeInstancing trees(&treeModel, &terrain);
    trees.generateTrees(50, 1428);

    glm::vec3 initialPos = glm::vec3(0.0f, 0.0f, 3.0f);
    Player player(initialPos, camera); // Передаем ссылку на камеру
    float startY = terrain.getHeightWorld(initialPos.x, initialPos.z);
    // Position.y - это позиция глаз, поэтому добавляем смещение
    player.getPosition().y = startY + player.getCollisionOffset();
    camera.Position = player.getPosition();
    // Начальная Позиция Камеры
    // camera.Position = glm::vec3(0.0f, 25.0f, 3.0f);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;

    renderer.initWater(camera.Zoom, 0.1f, 1000.0f);

    // Главный Цикл Рендеринга
    while (!glfwWindowShouldClose(window.getGLFWwindow())) {
        window.updateDisplay();
        deltaTime = window.getFrameTimeSeconds();
        player.update(deltaTime, terrain);
        inputHandler.processInput(window.getGLFWwindow(), camera, player, deltaTime);

        // --- ПЛОСКОСТИ ОТСЕЧЕНИЯ ---
        renderer.resetClipPlane();

        // refraction and reflection render
        renderer.renderWaterEffects(camera, terrain);

        // cleanup and reset
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Рендеринг всей сцены
        renderer.renderTerrain(terrain, camera, renderer.heightMapShader);
        renderer.renderScene(camera);
        renderer.renderSkybox(camera);
        renderer.renderWaterSurface(camera, deltaTime);
    }

    glDisable(GL_CLIP_DISTANCE0);
    return 0;
}