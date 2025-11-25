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
#include "graphics/Water/WaterRenderer.h"
#include "graphics/Water/WaterShader.h"

int main() {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    // Camera and Window
    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);

    // Renderer
    Renderer renderer(SCR_WIDTH, SCR_HEIGHT);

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

    // Shaders
    Shader pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag", ShaderType::PBR);
    Shader heightMapShader("res/shaders/heightmap.vert", "res/shaders/heightmap.frag");

    renderer.initIBL("res/textures/HDR/hillside.hdr");
    // renderer.addPBRModel(&sphere, &pbrShader, glm::vec3(-3, 0, 0), "res/textures/pbr/rusted_iron");
    // PBRMaterial mud = PBRMaterial::fromFolder("res/textures/PBR/grass");

    // Models
    // Model mountainCat("res/models/mountain_cat/mountaincat.obj");
    // Model mountainCat2("res/models/mountain_cat/mountaincat.obj");
    // renderer.addModel(&mountainCat, &pbrShader, glm::vec3(0, 0, 0));
    // renderer.addModel(&mountainCat2, &pbrShader, glm::vec3(0, 0, 0));

    // HeightMaps
    HeightMap terrain(
        "res/textures/terrain/iceland_heightmap.png",
        heightMapShader,
        "res/textures/PBR/aerial_grass/albedo.png",
        "res/textures/PBR/aerial_grass/normal.png",
        "res/textures/PBR/aerial_grass/arm.png"
    );

    Water water(20000.0f, 6.0f);


    // Spawning in center of model.
    // glm::vec3 center = mountainCat.GetCenter();
    camera.Position = glm::vec3(0.0f, 20.0f, 3.0f);
    // camera.Front = glm::normalize(center - camera.Position);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    std::cout << "GPU: " << glGetString(GL_RENDERER) << std::endl;

    glm::mat4 projection = glm::perspective(
        glm::radians(camera.Zoom),
        (float) SCR_WIDTH / (float) SCR_HEIGHT,
        0.1f,
        1000.0f
    );


    Loader loader;
    WaterShader waterShader;
    WaterRenderer waterRenderer(loader, &waterShader, projection);
    vector<WaterTile> waters;
    waters.emplace_back(75.0f, 75.0f, 0);

    // Main render cycle
    while (!glfwWindowShouldClose(window.getGLFWwindow())) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        Input::processInput(window.getGLFWwindow(), camera, deltaTime);

        // Clearing buffer
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // render Scene and Skybox
        renderer.renderTerrain(terrain, camera, heightMapShader);
        renderer.renderScene(camera);
        waterRenderer.render(waters, camera);
        // water.render(camera, *renderer.ibl, deltaTime, terrain);
        renderer.renderSkybox(camera);

        // Swap buffers and poll events
        glfwSwapBuffers(window.getGLFWwindow());
        glfwPollEvents();
    }


    return 0;
}
