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

// Структура для хранения PBR текстур материала
struct TerrainMaterial {
    unsigned int albedoTex = 0;
    unsigned int normalTex = 0;

    // ARM комбинированная текстура (если есть)
    unsigned int armTex = 0;

    // Раздельные текстуры (если ARM нет)
    unsigned int aoTex = 0;
    unsigned int roughnessTex = 0;
    unsigned int metallicTex = 0;

    // Флаг: true = используем ARM, false = используем раздельные
    bool useARM = true;
};

class HeightMap {
public:
    HeightMap(const std::string &path, Shader &shader,
              const std::string &dirGrass,
              const std::string &dirRock);

    void render(const Camera &camera, const glm::mat4 &projection, const glm::mat4 &view) const;

    ~HeightMap();

    unsigned int getHeightmapTexID() const;
    glm::vec2 getTerrainScale() const;
    float getHeightWorld(float xWorld, float zWorld) const;

private:
    int width = 0, height = 0;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
    std::vector<float> heights;

    // Два материала
    TerrainMaterial grassMaterial;
    TerrainMaterial rockMaterial;

    unsigned int heightmapTexID = 0;

    // Вспомогательные методы
    glm::vec3 calcNormal(int x, int y) const;
    float getHeight(int x, int y) const;
    std::string getTexturePath(const std::string &dir, const std::string &name) const;
    unsigned int loadTexture(const std::string &path, bool required = true) const;

    // Загрузка материала с автоопределением формата
    TerrainMaterial loadMaterial(const std::string &dir) const;

    // Привязка текстур материала
    void bindMaterial(const TerrainMaterial &mat, int startSlot, const std::string &prefix) const;
};