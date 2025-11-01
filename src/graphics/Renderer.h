#ifndef RENDERER_H
#define RENDERER_H
#pragma once
#include <glm/glm.hpp>
#include "../core/Camera.h"
#include "Shader.h"
#include "Model.h"
#include "LightManager.h"
#include "CubemapLoader.h"

class Renderer {
public:
    Renderer(unsigned int width, unsigned int height);
    ~Renderer();

    void renderScene(Camera& camera, Model& model, LightManager& lights);
    void renderSkybox(Camera& camera);

private:
    unsigned int SCR_WIDTH, SCR_HEIGHT;

    Shader pbrShader;
    Shader skyboxShader;

    unsigned int skyboxVAO, skyboxVBO;
    unsigned int cubemapTexture;

    void initSkybox();
};

#endif //RENDERER_H
