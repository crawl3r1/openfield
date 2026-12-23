#pragma once
#include <memory>

#include "../tools/Shader.h"
#include "../Model/Model.h"
#include "../tools/LightManager.h"
#include "../../core/Camera.h"
#include <vector>
#include "../PBR/IBLPrecompute.h"

#include "../Heightmap/Heightmap.h"
#include "../PBR/PBRMaterial.h"
#include "../Water/headers/WaterFrameBuffers.h"
#include "../Water/headers/WaterRenderer.h"
#include "../Water/headers/WaterShader.h"
#include "../Water/headers/WaterTile.h"
#include "../Water/toolbox/Loader.h"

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
    Shader modelShader;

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

    void initWater(float fov, float nearPlane, float farPlane);
    void renderWaterEffects(Camera& camera, HeightMap& terrain);
    void renderWaterSurface(Camera& camera, float deltaTime) const;
    void resetClipPlane() const;
private:
    void initSkybox();

    Loader waterLoader;
    WaterFrameBuffers waterFbos;
    WaterShader waterShader;
    WaterRenderer* waterRenderer;
    std::vector<WaterTile> waterTiles;
    const float WATER_HEIGHT = 0.0f;
};
