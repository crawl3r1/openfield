#ifndef OPENFIELD_RENDERER_H
#define OPENFIELD_RENDERER_H

#include "Shader.h"
#include "Model.h"
#include "../core/Camera.h"
#include "../graphics/CubemapLoader.h"
#include <glm/glm.hpp>
#include <vector>
#include <string>

struct DirLight {
    glm::vec3 direction;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
};

struct PointLight {
    glm::vec3 position;
    float constant;
    float linear;
    float quadratic;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
};

class Renderer {
public:
    unsigned int SCR_WIDTH;
    unsigned int SCR_HEIGHT;

    Shader pbrShader;
    Shader skyboxShader;

    DirLight dirLight;
    std::vector<PointLight> pointLights;

    // Skybox
    unsigned int skyboxVAO, skyboxVBO;
    unsigned int cubemapTexture;

    Renderer(unsigned int width, unsigned int height);
    ~Renderer();

    void renderScene(Camera& camera, Model& model);
    void renderSkybox(Camera& camera);

private:
    void initSkybox();
};

#endif //OPENFIELD_RENDERER_H
