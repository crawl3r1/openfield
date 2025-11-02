#pragma once
#include "Shader.h"
#include "Model.h"
#include "LightManager.h"
#include "../core/Camera.h"
#include "../graphics/CubemapLoader.h"
#include <vector>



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

    std::vector<Model*> models;

    Renderer(unsigned int width, unsigned int height);
    ~Renderer();


    void addModel(Model* model);
    void renderScene(Camera& camera);
    void renderSkybox(Camera& camera) const;


private:
    void initSkybox();
};
