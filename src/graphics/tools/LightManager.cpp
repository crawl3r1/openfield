#include "LightManager.h"

LightManager::LightManager() {
    // dirLight
    dirLight.direction = glm::normalize(glm::vec3(-0.6f, 0.4f, -0.8f));
    dirLight.ambient = glm::vec3(0.01f); // Минимальный вклад. IBL должен делать основную работу.
    dirLight.diffuse = glm::vec3(3.0f, 2.8f, 2.5f); // Увеличить яркость диффуза для сильного солнца (компенсировать Ambient)
    dirLight.specular = glm::vec3(3.0f); // Яркие блики

    // pointPositions
    glm::vec3 pointPositions[] = {
        glm::vec3(0.7f, 0.2f, 2.0f),
        glm::vec3(2.3f, -3.3f, -4.0f),
        glm::vec3(-4.0f, 2.0f, -12.0f),
        glm::vec3(0.0f, 0.0f, -3.0f)
    };

    for (int i = 0; i < 4; i++) {
        PointLight p;
        p.position = pointPositions[i];
        p.ambient = glm::vec3(0.05f);
        p.diffuse = glm::vec3(0.8f);
        p.specular = glm::vec3(1.0f);
        p.constant = 1.0f;
        p.linear = 0.09f;
        p.quadratic = 0.032f;
        pointLights.push_back(p);
    }
}

void LightManager::apply(Shader& shader) const {
    // dirLight
    shader.setVec3("dirLight.direction", dirLight.direction);
    shader.setVec3("dirLight.ambient", dirLight.ambient);
    shader.setVec3("dirLight.diffuse", dirLight.diffuse);
    shader.setVec3("dirLight.specular", dirLight.specular);

    // PointLight
    for (size_t i = 0; i < pointLights.size(); i++) {
        std::string idx = std::to_string(i);
        const auto &p = pointLights[i];
        shader.setVec3("pointLights[" + idx + "].position", p.position);
        shader.setVec3("pointLights[" + idx + "].ambient", p.ambient);
        shader.setVec3("pointLights[" + idx + "].diffuse", p.diffuse);
        shader.setVec3("pointLights[" + idx + "].specular", p.specular);
        shader.setFloat("pointLights[" + idx + "].constant", p.constant);
        shader.setFloat("pointLights[" + idx + "].linear", p.linear);
        shader.setFloat("pointLights[" + idx + "].quadratic", p.quadratic);
    }
}
