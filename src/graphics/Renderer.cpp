#include "Renderer.h"
#include <GL/glew.h>
#include <glm/gtc/matrix_transform.hpp>

Renderer::Renderer(unsigned int width, unsigned int height)
    : SCR_WIDTH(width), SCR_HEIGHT(height),
      pbrShader("res/shaders/pbr.vert", "res/shaders/pbr.frag"),
      skyboxShader("res/shaders/skybox.vert", "res/shaders/skybox.frag"),
      heightMapShader("res/shaders/heightmap.vert", "res/shaders/heightmap.frag")
{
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
    pbrShader.use();

    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom),
                                            (float) SCR_WIDTH / (float) SCR_HEIGHT,
                                            0.1f, 500.0f);
    glm::mat4 view = camera.GetViewMatrix();

    // Default model rendering
    for (const auto &obj: objects) {
        if (!obj.model || !obj.shader) continue;
        Shader *shader = obj.shader;
        shader->use();

        // Camera
        shader->setMat4("projection", projection);
        shader->setMat4("view", view);
        shader->setVec3("viewPos", camera.Position);

        lights.apply(*shader);

        if (ibl && shader->type == ShaderType::PBR) {
            ibl->bindMaps(*shader);
        }

        if (obj.pbrMaterial) {
            obj.pbrMaterial->bind(*shader, 3);
        }

        if (shader->type == ShaderType::PBR) {
            // Material (тут можно потом параметризовать для разных моделей)
            shader->setInt("material.diffuse", 0);
            shader->setInt("material.specular", 1);
            shader->setFloat("material.shininess", 32.0f);
        }

        shader->setMat4("model", obj.transform);
        obj.model->Draw(*shader);
    }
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

void Renderer::renderTerrain(HeightMap& terrain, Camera &camera, Shader& shader) const {
    shader.use();

    // view/projection
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH/(float)SCR_HEIGHT, 0.1f, 1000.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 model = glm::mat4(1.0f);
    // shader.use();
    shader.setMat4("model", model);
    shader.setMat4("projection", projection);
    shader.setMat4("view", view);
    shader.setVec3("viewPos", camera.Position);

    if (ibl) ibl->bindMaps(shader);
    lights.apply(shader);

    terrain.render(camera);
}
