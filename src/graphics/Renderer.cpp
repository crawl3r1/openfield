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

void Renderer::addModel(Model* model, Shader* shader, const glm::vec3& position) {
    RenderObject obj;
    obj.model = model;
    obj.shader = shader;
    obj.transform = glm::translate(glm::mat4(1.0f), position);
    objects.push_back(obj);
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

    for (auto& obj: objects) {
        Shader* shader = obj.shader;
        shader->use();

        // Camera
        shader->setMat4("projection", projection);
        shader->setMat4("view", view);
        shader->setVec3("viewPos", camera.Position);

        lights.apply(*shader);

        // Directional Light
        // shader->setVec3("dirLight.direction", dirLight.direction);
        // shader->setVec3("dirLight.ambient", dirLight.ambient);
        // shader->setVec3("dirLight.diffuse", dirLight.diffuse);
        // shader->setVec3("dirLight.specular", dirLight.specular);

        if (shader->type == ShaderType::PBR) {
            // Material (тут можно потом параметризовать для разных моделей)
            shader->setInt("material.diffuse", 0);
            shader->setInt("material.specular", 1);
            shader->setFloat("material.shininess", 32.0f);
        }

        // Point lights
        // for (size_t i = 0; i < pointLights.size(); ++i) {
        //     std::string idx = std::to_string(i);
        //     PointLight &light = pointLights[i];
        //     shader->setVec3("pointLights[" + idx + "].position", light.position);
        //     shader->setVec3("pointLights[" + idx + "].ambient", light.ambient);
        //     shader->setVec3("pointLights[" + idx + "].diffuse", light.diffuse);
        //     shader->setVec3("pointLights[" + idx + "].specular", light.specular);
        //     shader->setFloat("pointLights[" + idx + "].constant", light.constant);
        //     shader->setFloat("pointLights[" + idx + "].linear", light.linear);
        //     shader->setFloat("pointLights[" + idx + "].quadratic", light.quadratic);
        // }

        shader->setMat4("model", obj.transform);
        obj.model->Draw(*shader);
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