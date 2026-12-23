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
#include <random>

struct TerrainChunk {
    unsigned int VAO = 0, VBO = 0, IBO = 0;
    std::vector<float> vertices;
    std::vector<unsigned> indices;
    glm::vec2 chunkPos;
    int numStrips = 0;
    int numTrisPerStrip = 0;
};

// Structure for storing PBR material textures
struct TerrainMaterial {
    unsigned int albedoTex = 0;
    unsigned int normalTex = 0;

    // ARM combined texture (if available)
    unsigned int armTex = 0;

    // Separate textures (if no ARM)
    unsigned int aoTex = 0;
    unsigned int roughnessTex = 0;
    unsigned int metallicTex = 0;

    // Flag: true = use ARM, false = use separate
    bool useARM = true;
};

class HeightMap {
public:
    HeightMap(const std::string &path, Shader &shader,
              const std::string &dirGrass,
              const std::string &dirRock,
              bool procedural = false,
              int procSize = 1024,
              int seed = 42,
              float heightMultiplier = 1.0f
              );

    void render(const Camera &camera, const glm::mat4 &projection, const glm::mat4 &view) const;

    ~HeightMap();

    unsigned int getHeightmapTexID() const;
    glm::vec2 getTerrainScale() const;
    float getHeightWorld(float xWorld, float zWorld) const;
    const std::vector<float>& getHeightData() const { return heights; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }

private:
    int width = 0, height = 0;
    float terrainHeightMultiplier = 1.0f;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
    std::vector<float> heights;

    // Two materials
    TerrainMaterial grassMaterial;
    TerrainMaterial rockMaterial;

    unsigned int heightmapTexID = 0;

    // Helper methods
    glm::vec3 calcNormal(int x, int y) const;
    float getHeight(int x, int y) const;
    std::string getTexturePath(const std::string &dir, const std::string &name) const;
    unsigned int loadTexture(const std::string &path, bool required = true) const;

    // Load material with auto-detection of format
    TerrainMaterial loadMaterial(const std::string &dir) const;

    // Bind material textures
    void bindMaterial(const TerrainMaterial &mat, int startSlot, const std::string &prefix) const;

    // Procedural generation
    void generateProceduralTerrain(int size, int seed);
    void createChunksFromHeights();
    
    // Perlin noise implementation
    float fade(float t) const;
    float lerp(float t, float a, float b) const;
    float grad(int hash, float x, float y) const;
    float perlin(float x, float y) const;
    float fbm(float x, float y, int octaves, float persistence, float lacunarity) const;
    float ridgedNoise(float x, float y) const;
    
    static const int permutation[512];

};

// Procedural terrain (gorgeous!)

// Load from file (original behavior)
// HeightMap terrain3("heightmap.png", shader, "textures/grass", "textures/rock", false);