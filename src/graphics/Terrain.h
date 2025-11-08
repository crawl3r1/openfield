#ifndef TERRAIN_H
#define TERRAIN_H
#pragma once
#include "GL/glew.h"
#include "glm/glm.hpp"
#include <string>
#include <vector>
#include "Shader.h"
#include "../core/Camera.h"

class Terrain {
public:
    Terrain(const std::string& heightmapPath, float heightScale = 20.0f, float sizeScale = 1.0f);
    ~Terrain();

    void Draw(Shader& shader, Camera& camera);
    float getHeight(int x, int z) const;

private:
    unsigned int VAO, VBO, EBO;
    int width, height;
    std::vector<float> heights;
    GLuint terrainTexture;

    void generateMesh(const std::string& path, float heightScale, float sizeScale);
    void loadTexture(const std::string& path);
};



#endif //TERRAIN_H
