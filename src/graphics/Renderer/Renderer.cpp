#include "Renderer.h"
#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>

Renderer::Renderer(unsigned int width, unsigned int height)
    : SCR_WIDTH(width), SCR_HEIGHT(height),
      pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag"),
      skyboxShader("res/shaders/skybox/skybox.vert", "res/shaders/skybox/skybox.frag"),
      heightMapShader("res/shaders/heightmap/heightmap.vert", "res/shaders/heightmap/heightmap.frag"),
      modelShader("res/shaders/model/model.vert", "res/shaders/model/model.frag")
{
    initSkybox();

    skyboxShader.use();
    skyboxShader.setInt("skybox", 0);

    waterRenderer = nullptr;
}

Renderer::~Renderer() {
    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);
    if (waterRenderer != nullptr) {
        delete waterRenderer;
    }
}

void Renderer::initIBL(const std::string &hdrPath) {
    ibl = std::make_unique<IBLPrecompute>();
    ibl->init(hdrPath);
}

void Renderer::addModel(Model *model, Shader *shader, const glm::vec3 &position) {
    RenderObject obj{};
    obj.model = model;
    obj.shader = shader;
    obj.transform = glm::translate(glm::mat4(1.0f), position);
    objects.push_back(obj);
}

void Renderer::addPBRModel(Model *model, Shader *shader, const glm::vec3 &position, const std::string &pbrFolder) {
    RenderObject obj;
    obj.model = model;
    obj.shader = shader;
    obj.transform = glm::translate(glm::mat4(1.0f), position);
    obj.pbrMaterial = std::make_shared<PBRMaterial>(PBRMaterial::fromFolder(pbrFolder));
    objects.push_back(obj);
}

void Renderer::initSkybox() {
    float skyboxVertices[] = {
        // positions
        -1.0f, 1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,

        -1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, -1.0f,
        -1.0f, 1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,

        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f, 1.0f,
        -1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, -1.0f, 1.0f,
        -1.0f, -1.0f, 1.0f,

        -1.0f, 1.0f, -1.0f,
        1.0f, 1.0f, -1.0f,
        1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, 1.0f,
        -1.0f, 1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, -1.0f,
        1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f, 1.0f,
        1.0f, -1.0f, 1.0f
    };

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), static_cast<void *>(nullptr));
}

void Renderer::renderScene(Camera &camera) const {
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                                            (float) SCR_WIDTH / (float) SCR_HEIGHT,
                                            0.1f, 500.0f);
    glm::mat4 view = camera.GetViewMatrix();

    // === НАСТРОЙКА ДЛЯ ПРОЗРАЧНЫХ ОБЪЕКТОВ ===
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_CULL_FACE);  // Двусторонняя трава

    for (const auto &obj: objects) {
        if (!obj.model || !obj.shader) continue;
        Shader *shader = obj.shader;
        shader->use();

        // Camera
        shader->setMat4("projection", projection);
        shader->setMat4("view", view);
        shader->setVec3("viewPos", camera.Position);

        // Directional Light
        shader->setVec3("dirLight.direction", glm::vec3(-0.2f, -1.0f, -0.3f));
        shader->setVec3("dirLight.ambient", glm::vec3(0.3f, 0.3f, 0.3f));
        shader->setVec3("dirLight.diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
        shader->setVec3("dirLight.specular", glm::vec3(1.0f, 1.0f, 1.0f));

        // Point Lights
        glm::vec3 pointLightPositions[] = {
            glm::vec3( 0.7f,  20.2f,  2.0f),
            glm::vec3( 2.3f,  20.3f, -4.0f),
            glm::vec3(-4.0f,  20.0f, -12.0f),
            glm::vec3( 0.0f,  20.0f, -3.0f)
        };

        for (int i = 0; i < 4; i++) {
            std::string base = "pointLights[" + std::to_string(i) + "]";
            shader->setVec3(base + ".position", pointLightPositions[i]);
            shader->setVec3(base + ".ambient", glm::vec3(0.05f, 0.05f, 0.05f));
            shader->setVec3(base + ".diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
            shader->setVec3(base + ".specular", glm::vec3(1.0f, 1.0f, 1.0f));
            shader->setFloat(base + ".constant", 1.0f);
            shader->setFloat(base + ".linear", 0.09f);
            shader->setFloat(base + ".quadratic", 0.032f);
        }

        // Material
        shader->setInt("material.diffuse", 0);
        shader->setInt("material.specular", 1);
        shader->setFloat("material.shininess", 32.0f);

        // IBL для PBR шейдеров
        if (ibl && shader->type == ShaderType::PBR) {
            ibl->bindMaps(*shader);
        }

        // PBR Material если есть
        if (obj.pbrMaterial) {
            obj.pbrMaterial->bind(*shader, 3);
        }

        shader->setMat4("model", obj.transform);
        obj.model->Draw(*shader);
    }

    // === ВОССТАНАВЛИВАЕМ СОСТОЯНИЕ ===
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glDisable(GL_BLEND);
}

void Renderer::renderSkybox(Camera &camera) const {
    if (!ibl) return;

    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_FALSE);

    skyboxShader.use();
    glm::mat4 view = glm::mat4(glm::mat3(camera.GetViewMatrix()));
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                                            (float) SCR_WIDTH / (float) SCR_HEIGHT,
                                            0.1f, 500.0f);
    skyboxShader.setMat4("view", view);
    skyboxShader.setMat4("projection", projection);


    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, ibl->getEnvCubemap());
    glBindVertexArray(skyboxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    // glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    // glBindVertexArray(skyboxVAO);
    // glActiveTexture(GL_TEXTURE0);
    // glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    // glDrawArrays(GL_TRIANGLES, 0, 36);
    // glBindVertexArray(0);
    //
    // glDepthFunc(GL_LESS);
    // glDepthMask(GL_TRUE);
}

void Renderer::renderTerrain(HeightMap &terrain, Camera &camera, Shader &shader) const {
    shader.use();

    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float) SCR_WIDTH / (float) SCR_HEIGHT, 0.1f,
                                            1000.0f);
    glm::mat4 view = camera.GetViewMatrix();

    // Здесь — shader для других задач (если нужен) — оставляем; но для террейна вызовем render с матрицами:
    if (ibl) ibl->bindMaps(shader);
    lights.apply(shader);

    // ВЫЗЫВАЕМ НОВЫЙ render, чтобы HeightMap сам поставил свои униформы
    terrain.render(camera, projection, view);
}

void Renderer::initWater(float fov, float nearPlane, float farPlane) {
    glm::mat4 projection = glm::perspective(glm::radians(fov), (float) SCR_WIDTH / (float) SCR_HEIGHT, nearPlane,
                                            farPlane);
    waterRenderer = new WaterRenderer(waterLoader, &waterShader, projection, &waterFbos);
    waterTiles.emplace_back(75.0f, 75.0f, WATER_HEIGHT);
    glEnable(GL_CLIP_DISTANCE0);
}

void Renderer::renderWaterEffects(Camera &camera, HeightMap &terrain) {
    if (waterRenderer == nullptr) return;
    glm::vec4 reflectionClipPlane(0.0f, 1.0f, 0.0f, -WATER_HEIGHT + 0.5f);
    glm::vec4 refractionClipPlane(0.0f, -1.0f, 0.0f, WATER_HEIGHT + 0.5f);

    waterFbos.bindReflectionFrameBuffer();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    float distance = 2.0f * (camera.getPosition().y - WATER_HEIGHT);
    camera.getPosition().y -= distance;
    camera.invertPitch();

    heightMapShader.use();
    heightMapShader.setVec4("plane", reflectionClipPlane);

    renderSkybox(camera);

    camera.getPosition().y += distance;
    camera.invertPitch();
    waterFbos.unbindCurrentFrameBuffer(SCR_WIDTH, SCR_HEIGHT);

    waterFbos.bindRefractionFrameBuffer();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    heightMapShader.use();
    heightMapShader.setVec4("plane", refractionClipPlane);
    renderSkybox(camera);

    renderTerrain(terrain, camera, heightMapShader);

    waterFbos.unbindCurrentFrameBuffer(SCR_WIDTH, SCR_HEIGHT);
}

void Renderer::resetClipPlane() const {
    glm::vec4 neutralClipPlane(0.0f, 0.0f, 0.0f, 10000.0f);
    heightMapShader.use();
    heightMapShader.setVec4("plane", neutralClipPlane);
}

void Renderer::renderWaterSurface(Camera &camera, float deltaTime) const {
    if (waterRenderer == nullptr) return;
    glDisable(GL_CULL_FACE);

    glm::vec3 sunPos(1000.0f, 1000.0f, -1000.0f);
    glm::vec3 sunColor(1.3f, 1.3f, 1.3f);
    Light sun(sunPos, sunColor);
    waterRenderer->render(waterTiles, camera, deltaTime, &sun);

    glEnable(GL_CULL_FACE);
}
