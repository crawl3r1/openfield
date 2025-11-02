#include "Renderer.h"
#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>

Renderer::Renderer(unsigned int width, unsigned int height)
    : SCR_WIDTH(width), SCR_HEIGHT(height),
      pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag"),
      skyboxShader("res/shaders/skybox.vert", "res/shaders/skybox.frag") {

    initSkybox();

    std::vector<std::string> faces{
        "res/textures/skybox/right.jpg",
        "res/textures/skybox/left.jpg",
        "res/textures/skybox/top.jpg",
        "res/textures/skybox/bottom.jpg",
        "res/textures/skybox/front.jpg",
        "res/textures/skybox/back.jpg"
    };
    cubemapTexture = CubemapLoader::loadCubemap(faces);

    skyboxShader.use();
    skyboxShader.setInt("skybox", 0);
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);
}

void Renderer::addModel(Model* model) {
    models.push_back(model);
}

void Renderer::initSkybox() {
    float skyboxVertices[] = {
        // positions
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
}

void Renderer::renderScene(Camera& camera) {
    pbrShader.use();

    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                                            (float)SCR_WIDTH / (float)SCR_HEIGHT,
                                            0.1f, 100.0f);
    glm::mat4 view = camera.GetViewMatrix();
    pbrShader.setMat4("projection", projection);
    pbrShader.setMat4("view", view);
    pbrShader.setVec3("viewPos", camera.Position);

    // Directional light
    pbrShader.setVec3("dirLight.direction", dirLight.direction);
    pbrShader.setVec3("dirLight.ambient", dirLight.ambient);
    pbrShader.setVec3("dirLight.diffuse", dirLight.diffuse);
    pbrShader.setVec3("dirLight.specular", dirLight.specular);

    // Material (тут можно потом параметризовать для разных моделей)
    pbrShader.setInt("material.diffuse", 0);
    pbrShader.setInt("material.specular", 1);
    pbrShader.setFloat("material.shininess", 32.0f);

    // Point lights
    for (size_t i = 0; i < pointLights.size(); ++i) {
        std::string idx = std::to_string(i);
        PointLight &light = pointLights[i];
        pbrShader.setVec3("pointLights[" + idx + "].position", light.position);
        pbrShader.setVec3("pointLights[" + idx + "].ambient", light.ambient);
        pbrShader.setVec3("pointLights[" + idx + "].diffuse", light.diffuse);
        pbrShader.setVec3("pointLights[" + idx + "].specular", light.specular);
        pbrShader.setFloat("pointLights[" + idx + "].constant", light.constant);
        pbrShader.setFloat("pointLights[" + idx + "].linear", light.linear);
        pbrShader.setFloat("pointLights[" + idx + "].quadratic", light.quadratic);
    }

    // Render all models
    for (auto& m : models) {
        glm::mat4 modelMat = glm::mat4(1.0f); // можно хранить transform в Model
        pbrShader.setMat4("model", modelMat);
        m->Draw(pbrShader);
    }
}

void Renderer::renderSkybox(Camera &camera) const {
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    skyboxShader.use();
    glm::mat4 view = glm::mat4(glm::mat3(camera.GetViewMatrix()));
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                                            (float)SCR_WIDTH / (float)SCR_HEIGHT,
                                            0.1f, 100.0f);
    skyboxShader.setMat4("view", view);
    skyboxShader.setMat4("projection", projection);

    glBindVertexArray(skyboxVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
}