#pragma once
#include "../../core/Camera.h"
#include "../tools/Shader.h"

#include <vector>
#include <iostream>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <string>

struct TerrainChunk {
    unsigned int VAO = 0, VBO = 0, IBO = 0;
    std::vector<float> vertices;
    std::vector<unsigned> indices;
    glm::vec2 chunkPos;
    int numStrips = 0;
    int numTrisPerStrip = 0;
};

class HeightMap {
public:
    // Объявление конструктора
    HeightMap(const std::string &path, Shader &shader,
              const std::string &dirGrass,
              const std::string &dirRock);

    // Объявление метода рендера
    void render(const Camera &camera, const glm::mat4 &projection, const glm::mat4 &view) const;

    // Объявление деструктора
    ~HeightMap();

    // Геттеры
    unsigned int getHeightmapTexID() const;
    glm::vec2 getTerrainScale() const;

private:
    int width = 0, height = 0;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
    std::vector<float> heights;

    // Приватные члены для двух материалов
    unsigned int albedoTex = 0, normalTex = 0, armTex = 0;
    unsigned int albedoTexRock = 0, normalTexRock = 0, armTexRock = 0;

    unsigned int heightmapTexID = 0;

    // Объявление вспомогательных методов
    glm::vec3 calcNormal(int x, int y) const;
    float getHeight(int x, int y) const;
    std::string getTexturePath(const std::string &dir, const std::string &name) const;
    unsigned int loadTexture(const std::string &path) const;
};