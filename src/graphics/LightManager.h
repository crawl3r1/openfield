#pragma once
#ifndef LIGHTMANAGER_H
#define LIGHTMANAGER_H
#include "glm/glm.hpp"
#include <vector>
#include "Shader.h"

struct DirectionalLight {
    glm::vec3 direction;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
};

struct PointLight {
    glm::vec3 position;
    glm::vec3 ambient;
    glm::vec3 diffuse;
    glm::vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

class LightManager {
public:
    DirectionalLight dirLight;
    std::vector<PointLight> pointLights;

    LightManager();

    void apply(Shader& shader) const;
};



#endif //LIGHTMANAGER_H
