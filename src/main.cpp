#include "GL/glew.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include "stb_image.h"
#include "graphics/Shader.h"
#include "core/Camera.h"
#include "graphics/Model.h"

void framebuffer_size_callback(GLFWwindow *window, int width, int height);

void mouse_callback(GLFWwindow *window, double xpos, double ypos);

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);

void processInput(GLFWwindow *window);

unsigned int loadTexture(const char *path);

namespace {
    const unsigned int SCR_WIDTH = 1920;
    const unsigned int SCR_HEIGHT = 1200;

    Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
    float lastX = 1920.0f / 2.0f;
    float lastY = 1200.0f / 2.0f;
    bool firstMouse = true;

    float deltaTime = 0.0f;
    float lastFrame = 0.0f;
}

using std::vector;
using std::string;
using std::cout;
using std::endl;

int main(void) {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "openfield", NULL, NULL);
    if (!window) {
        cout << "Failed to create GLFW window." << '\n';
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        cout << "GLEW_ERROR" << '\n';
        glfwTerminate();
        return -1;
    }
    cout << glGetString(GL_VERSION) << '\n';

    glEnable(GL_DEPTH_TEST);

    Shader pbr("res/shaders/pbr.vert", "res/shaders/pbr.frag");
    Shader simpleCube("res/shaders/simplecube.vert", "res/shaders/simplecube.frag");

    Model ourModel("res/models/mountain_cat/mountaincat.obj");
    glm::vec3 center = ourModel.GetCenter();
    std::cout << "Model center: " << center.x << ", " << center.y << ", " << center.z << '\n';
    camera.Position = center + glm::vec3(0.0f, 2.0f, 3.0f);
    camera.Front = glm::normalize(center - camera.Position);

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window)) {
        // per frame-time logic
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // process input
        // -------------
        processInput(window);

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
        pbr.setInt("material.diffuse", 0);  // Diffuse texture (diffuse.jpg)
        pbr.setInt("material.specular", 1); // Specular texture (specular.jpg)
        pbr.setFloat("material.shininess", 32.0f); // Approximate shininess, could use roughness.jpg inversely

        // Set view position
        pbr.setVec3("viewPos", camera.Position);

        // Directional light
        pbr.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        pbr.setVec3("dirLight.ambient", 0.05f, 0.05f, 0.05f);
        pbr.setVec3("dirLight.diffuse", 0.4f, 0.4f, 0.4f);
        pbr.setVec3("dirLight.specular", 0.5f, 0.5f, 0.5f);

        // Point lights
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

        /* Swap front and back buffers */
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camera.ProcessKeyboard(TOP, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        camera.ProcessKeyboard(BOTTOM, deltaTime);
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

unsigned int loadTexture(char const *path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, format == GL_RGBA ? GL_CLAMP_TO_EDGE : GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, format == GL_RGBA ? GL_CLAMP_TO_EDGE : GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        cout << "Texture failed to load at path: " << path << '\n';
        stbi_image_free(data);
    }
    return textureID;
}