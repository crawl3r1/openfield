#include "core/Window.h"
#include "core/Input.h"
#include "core/Camera.h"
#include "graphics/Shader.h"
#include "graphics/Model.h"
#include "graphics/Texture.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

#include "graphics/CubemapLoader.h"

int main() {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    Window window(SCR_WIDTH, SCR_HEIGHT, "openfield");
    window.setCamera(&camera);

    Shader skyboxShader("res/shaders/skybox.vert", "res/shaders/skybox.frag");
    Shader pbr("res/shaders/pbr.vert", "res/shaders/pbr.frag");

    Model ourModel("res/models/mountain_cat/mountaincat.obj");
    glm::vec3 center = ourModel.GetCenter();
    camera.Position = center + glm::vec3(0.0f, 2.0f, 3.0f);
    camera.Front = glm::normalize(center - camera.Position);

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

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

    unsigned int skyboxVAO, skyboxVBO;
    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    vector<string> faces{
        "res/textures/skybox/right.jpg",
        "res/textures/skybox/left.jpg",
        "res/textures/skybox/top.jpg",
        "res/textures/skybox/bottom.jpg",
        "res/textures/skybox/front.jpg",
        "res/textures/skybox/back.jpg"
    };
    unsigned int cubemapTexture = CubemapLoader::loadCubemap(faces);

    skyboxShader.use();
    skyboxShader.setInt("skybox", 0);

    while (!glfwWindowShouldClose(window.getGLFWwindow())) {
        // per frame-time logic
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        Input::processInput(window.getGLFWwindow(), camera, deltaTime);

        // Render
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Shader
        pbr.use();

        // Set view/projection matrices
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = camera.GetViewMatrix();
        pbr.setMat4("projection", projection);
        pbr.setMat4("view", view);

        // Set model matrix
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
        model = glm::scale(model, glm::vec3(1.0f, 1.0f, 1.0f));
        pbr.setMat4("model", model);

        // Set material properties (assume Model handles texture binding)
        pbr.setInt("material.diffuse", 0);
        pbr.setInt("material.specular", 1);
        pbr.setFloat("material.shininess", 32.0f);

        // Set view position
        pbr.setVec3("viewPos", camera.Position);

        // Directional light
        pbr.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        pbr.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.05f);
        pbr.setVec3("dirLight.diffuse", 0.4f, 0.4f, 0.4f);
        pbr.setVec3("dirLight.specular", 0.5f, 0.5f, 0.5f);

        // Light setup (как в оригинале)
        glm::vec3 pointLightPositions[] = {
            glm::vec3(0.7f, 0.2f, 2.0f),
            glm::vec3(2.3f, -3.3f, -4.0f),
            glm::vec3(-4.0f, 2.0f, -12.0f),
            glm::vec3(0.0f, 0.0f, -3.0f)
        };

        for (unsigned int i = 0; i < 4; i++)
        {
            std::string number = std::to_string(i);
            pbr.setVec3("pointLights[" + number + "].position", pointLightPositions[i]);
            pbr.setFloat("pointLights[" + number + "].constant", 1.0f);
            pbr.setFloat("pointLights[" + number + "].linear", 0.09f);
            pbr.setFloat("pointLights[" + number + "].quadratic", 0.032f);
            pbr.setVec3("pointLights[" + number + "].ambient", 0.05f, 0.05f, 0.05f);
            pbr.setVec3("pointLights[" + number + "].diffuse", 0.8f, 0.8f, 0.8f);
            pbr.setVec3("pointLights[" + number + "].specular", 1.0f, 1.0f, 1.0f);
        }

        ourModel.Draw(pbr);

        // draw skybox as last
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        skyboxShader.use();
        view = glm::mat4(glm::mat3(camera.GetViewMatrix()));
        skyboxShader.setMat4("view", view);
        skyboxShader.setMat4("projection", projection);

        // skybox cube
        glBindVertexArray(skyboxVAO);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glBindVertexArray(0);

        glDepthFunc(GL_LESS);
        glDepthMask(GL_TRUE);

        glfwSwapBuffers(window.getGLFWwindow());
        glfwPollEvents();
    }
    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);

    return 0;
}
