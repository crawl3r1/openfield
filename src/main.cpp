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
#include <cstdlib>
#include <ctime>
#include <print>

#include "entities/Player.h"

int main() {
    // glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    // glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    // glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    // glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        exit(-1);
    }

    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode *mode = glfwGetVideoMode(monitor);
    std::cout << mode->width << " // " << mode->height << '\n';

    const unsigned int SCR_WIDTH = mode->width;
    const unsigned int SCR_HEIGHT = mode->height;

    // Camera and Window
    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);
    Input inputHandler;

    // Renderer
    Renderer renderer(SCR_WIDTH, SCR_HEIGHT);

    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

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

    // Shaders
    Shader pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag", ShaderType::PBR);
    Shader modelShader("res/shaders/model/model.vert", "res/shaders/model/model.frag");

    renderer.initIBL("res/textures/HDR/puresky.hdr");
    PBRMaterial material = PBRMaterial::fromFolder("res/models/mountain_cat");
    // PBRMaterial pbrMaterial = PBRMaterial::fromFolder("res/models/grass");
    Model grass("res/models/grass_gltf/grass_bermuda_01_1k.glb");
    Model mountainCat("res/models/mountain_cat/mountaincat.obj");
    // grass.loadPBRMaterialsFromFolder("res/models/grass/textures");
    // renderer.addModel(&grass, &pbrShader, glm::vec3(0, 30, 0));
    renderer.addModel(&mountainCat, &modelShader, glm::vec3(0.0f, 20.0f, 0.0f));
    renderer.addModel(&grass, &modelShader, glm::vec3(0.0f, 30.0f, 0.0f));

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

    glm::vec3 initialPos = glm::vec3(0.0f, 0.0f, 3.0f);
    Player player(initialPos, camera);
    float startY = terrain.getHeightWorld(initialPos.x, initialPos.z);
    player.getPosition().y = startY + player.getCollisionOffset();
    camera.Position = player.getPosition();

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;

    renderer.initWater(camera.Zoom, 0.1f, 1000.0f);

    while (!glfwWindowShouldClose(window.getGLFWwindow())) {
        window.updateDisplay();
        deltaTime = window.getFrameTimeSeconds();

        player.update(deltaTime, terrain);
        inputHandler.processInput(window.getGLFWwindow(), camera, player, deltaTime);

        renderer.resetClipPlane();
        renderer.renderWaterEffects(camera, terrain);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Rendering
        renderer.renderTerrain(terrain, camera, renderer.heightMapShader);
        renderer.renderScene(camera);
        renderer.renderSkybox(camera);
        renderer.renderWaterSurface(camera, deltaTime);

        glfwSwapBuffers(window.getGLFWwindow());
        glfwPollEvents();
    }

    glDisable(GL_CLIP_DISTANCE0);

    return 0;
}
