#pragma once
#include <memory>

#include "Shader.h"
#include "Model.h"
#include "LightManager.h"
#include "../core/Camera.h"
#include "../graphics/CubemapLoader.h"
#include <vector>
#include "PBR/IBLPrecompute.h"

#include "Heightmap.h"
#include "Terrain.h"
#include "PBR/PBRMaterial.h"

struct RenderObject{
    Model* model;
    Shader* shader;
    glm::mat4 transform;
    std::shared_ptr<PBRMaterial> pbrMaterial;
};

class Renderer {
public:
    unsigned int SCR_WIDTH;
    unsigned int SCR_HEIGHT;

    Shader pbrShader;
    Shader skyboxShader;
    Shader heightMapShader;

    LightManager lights;

    // Skybox
    unsigned int skyboxVAO, skyboxVBO;
    unsigned int cubemapTexture;

    DirectionalLight dirLight;
    std::vector<PointLight> pointLights;
    std::vector<RenderObject> objects;

    std::unique_ptr<IBLPrecompute> ibl;

    Renderer(unsigned int width, unsigned int height);
    ~Renderer();

    void initIBL(const std::string& hdrPath);
    void addModel(Model* model, Shader* shader, const glm::vec3& position = glm::vec3(0.0f));
    void addPBRModel(Model* model, Shader* shader, const glm::vec3& position = glm::vec3(0.0f), const std::string& pbrFolder = "res");
    void renderScene(Camera& camera) const;
    void renderSkybox(Camera& camera) const;
    void renderTerrain(HeightMap& terrain, Camera& camera, Shader& shader) const;

private:
    void initSkybox();
};
