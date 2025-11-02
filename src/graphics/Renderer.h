#pragma once
#include "Shader.h"
#include "Model.h"
#include "LightManager.h"
#include "../core/Camera.h"
#include "../graphics/CubemapLoader.h"
#include <vector>

struct RenderObject{
    Model* model;
    Shader* shader;
    glm::mat4 transform;
};

class Renderer {
public:
    unsigned int SCR_WIDTH;
    unsigned int SCR_HEIGHT;

    Shader pbrShader;
    Shader skyboxShader;

    LightManager lights;

    // Skybox
    unsigned int skyboxVAO, skyboxVBO;
    unsigned int cubemapTexture;

    DirectionalLight dirLight;
    std::vector<PointLight> pointLights;

    std::vector<RenderObject> objects;

    Renderer(unsigned int width, unsigned int height);
    ~Renderer();


    void addModel(Model* model, Shader* shader, const glm::vec3& position = glm::vec3(0.0f));
    void renderScene(Camera& camera);
    void renderSkybox(Camera& camera) const;


private:
    void initSkybox();
};
