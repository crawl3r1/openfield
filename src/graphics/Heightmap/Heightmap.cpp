#include "Heightmap.h"
#include <GL/glew.h>
#include <filesystem>

// =========================================================================
// Perlin Noise Implementation
// =========================================================================

// Permutation table for Perlin noise
const int HeightMap::permutation[512] = {
    151, 160, 137, 91, 90, 15, 131, 13, 201, 95, 96, 53, 194, 233, 7, 225, 140, 36, 103, 30, 69, 142,
    8, 99, 37, 240, 21, 10, 23, 190, 6, 148, 247, 120, 234, 75, 0, 26, 197, 62, 94, 252, 219, 203, 117,
    35, 11, 32, 57, 177, 33, 88, 237, 149, 56, 87, 174, 20, 125, 136, 171, 168, 68, 175, 74, 165, 71,
    134, 139, 48, 27, 166, 77, 146, 158, 231, 83, 111, 229, 122, 60, 211, 133, 230, 220, 105, 92, 41,
    55, 46, 245, 40, 244, 102, 143, 54, 65, 25, 63, 161, 1, 216, 80, 73, 209, 76, 132, 187, 208, 89,
    18, 169, 200, 196, 135, 130, 116, 188, 159, 86, 164, 100, 109, 198, 173, 186, 3, 64, 52, 217, 226,
    250, 124, 123, 5, 202, 38, 147, 118, 126, 255, 82, 85, 212, 207, 206, 59, 227, 47, 16, 58, 17, 182,
    189, 28, 42, 223, 183, 170, 213, 119, 248, 152, 2, 44, 154, 163, 70, 221, 153, 101, 155, 167, 43,
    172, 9, 129, 22, 39, 253, 19, 98, 108, 110, 79, 113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
    228, 251, 34, 242, 193, 238, 210, 144, 12, 191, 179, 162, 241, 81, 51, 145, 235, 249, 14, 239,
    107, 49, 192, 214, 31, 181, 199, 106, 157, 184, 84, 204, 176, 115, 121, 50, 45, 127, 4, 150, 254,
    138, 236, 205, 93, 222, 114, 67, 29, 24, 72, 243, 141, 128, 195, 78, 66, 215, 61, 156, 180,
    // Repeat
    151, 160, 137, 91, 90, 15, 131, 13, 201, 95, 96, 53, 194, 233, 7, 225, 140, 36, 103, 30, 69, 142,
    8, 99, 37, 240, 21, 10, 23, 190, 6, 148, 247, 120, 234, 75, 0, 26, 197, 62, 94, 252, 219, 203, 117,
    35, 11, 32, 57, 177, 33, 88, 237, 149, 56, 87, 174, 20, 125, 136, 171, 168, 68, 175, 74, 165, 71,
    134, 139, 48, 27, 166, 77, 146, 158, 231, 83, 111, 229, 122, 60, 211, 133, 230, 220, 105, 92, 41,
    55, 46, 245, 40, 244, 102, 143, 54, 65, 25, 63, 161, 1, 216, 80, 73, 209, 76, 132, 187, 208, 89,
    18, 169, 200, 196, 135, 130, 116, 188, 159, 86, 164, 100, 109, 198, 173, 186, 3, 64, 52, 217, 226,
    250, 124, 123, 5, 202, 38, 147, 118, 126, 255, 82, 85, 212, 207, 206, 59, 227, 47, 16, 58, 17, 182,
    189, 28, 42, 223, 183, 170, 213, 119, 248, 152, 2, 44, 154, 163, 70, 221, 153, 101, 155, 167, 43,
    172, 9, 129, 22, 39, 253, 19, 98, 108, 110, 79, 113, 224, 232, 178, 185, 112, 104, 218, 246, 97,
    228, 251, 34, 242, 193, 238, 210, 144, 12, 191, 179, 162, 241, 81, 51, 145, 235, 249, 14, 239,
    107, 49, 192, 214, 31, 181, 199, 106, 157, 184, 84, 204, 176, 115, 121, 50, 45, 127, 4, 150, 254,
    138, 236, 205, 93, 222, 114, 67, 29, 24, 72, 243, 141, 128, 195, 78, 66, 215, 61, 156, 180
};

float HeightMap::fade(float t) const {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

float HeightMap::lerp(float t, float a, float b) const {
    return a + t * (b - a);
}

float HeightMap::grad(int hash, float x, float y) const {
    int h = hash & 7;
    float u = h < 4 ? x : y;
    float v = h < 4 ? y : x;
    return ((h & 1) ? -u : u) + ((h & 2) ? -2.0f * v : 2.0f * v);
}

float HeightMap::perlin(float x, float y) const {
    int X = (int) std::floor(x) & 255;
    int Y = (int) std::floor(y) & 255;

    x -= std::floor(x);
    y -= std::floor(y);

    float u = fade(x);
    float v = fade(y);

    int A = permutation[X] + Y;
    int B = permutation[X + 1] + Y;

    return lerp(v,
                lerp(u, grad(permutation[A], x, y), grad(permutation[B], x - 1, y)),
                lerp(u, grad(permutation[A + 1], x, y - 1), grad(permutation[B + 1], x - 1, y - 1))
    );
}

float HeightMap::fbm(float x, float y, int octaves, float persistence, float lacunarity) const {
    float total = 0.0f;
    float frequency = 1.0f;
    float amplitude = 1.0f;
    float maxValue = 0.0f;

    for (int i = 0; i < octaves; i++) {
        total += perlin(x * frequency, y * frequency) * amplitude;
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= lacunarity;
    }

    return total / maxValue;
}

float HeightMap::ridgedNoise(float x, float y) const {
    float n = perlin(x, y);
    return 1.0f - std::abs(n);
}

// =========================================================================
// Procedural Terrain Generation
// =========================================================================

void HeightMap::generateProceduralTerrain(int size, int seed) {
    width = size;
    height = size;
    heights.resize(width * height);

    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dist(0.0f, 1000.0f);

    float offsetX = dist(rng);
    float offsetY = dist(rng);

    // ENHANCED Parameters for dramatic mountainous terrain
    const float continentScale = 0.0003f; // Massive continental features
    const float mountainScale = 0.0015f; // Large mountain ranges
    const float hillScale = 0.004f; // Rolling hills
    const float detailScale = 0.00f; // Fine details
    const float microScale = 0.02f; // Micro details (rocks, bumps)

    std::cout << "Generating procedural terrain (size: " << size << ", heightMult: "
            << terrainHeightMultiplier << ")..." << std::endl;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float fx = (x + offsetX);
            float fy = (y + offsetY);

            // 1. Continental base - very large smooth features
            float continents = fbm(fx * continentScale, fy * continentScale, 4, 0.5f, 2.0f);
            continents = continents * 80.0f;

            // 2. Mountain ranges - sharp peaks and ridges
            float mountains = 0.0f;
            {
                float ridgeNoise1 = ridgedNoise(fx * mountainScale, fy * mountainScale);
                float ridgeNoise2 = ridgedNoise(fx * mountainScale * 2.3f, fy * mountainScale * 2.3f);

                // Combine multiple ridge layers for complexity
                mountains = ridgeNoise1 * 180.0f + ridgeNoise2 * 90.0f;

                // Make mountains steeper with power function
                mountains = std::pow(mountains / 270.0f, 1.8f) * 270.0f;

                // Add mountain mask - not everywhere should be mountains
                float mountainMask = fbm(fx * continentScale * 2.0f, fy * continentScale * 2.0f, 3, 0.5f, 2.0f);
                mountainMask = glm::smoothstep(-0.2f, 0.6f, mountainMask);
                mountains *= mountainMask;
            }

            // 3. Hills and valleys
            float hills = fbm(fx * hillScale, fy * hillScale, 5, 0.55f, 2.1f) * 60.0f;

            // 4. Steep cliffs and outcrops
            float cliffs = 0.0f;
            {
                float cliffNoise = ridgedNoise(fx * 0.008f, fy * 0.008f);
                cliffNoise = std::pow(cliffNoise, 3.0f); // Very steep
                cliffs = cliffNoise * 120.0f;

                // Cliff mask - sparse distribution
                float cliffMask = fbm(fx * 0.002f, fy * 0.002f, 2, 0.5f, 2.0f);
                cliffMask = glm::smoothstep(0.4f, 0.8f, cliffMask);
                cliffs *= cliffMask;
            }

            // 5. Fine details
            float details = fbm(fx * detailScale, fy * detailScale, 4, 0.45f, 2.3f) * 15.0f;

            // 6. Micro details (small rocks, bumps)
            float micro = fbm(fx * microScale, fy * microScale, 3, 0.35f, 2.5f) * 5.0f;

            // 7. Valleys (carved features)
            float valleys = (1.0f - fbm(fx * 0.003f, fy * 0.003f, 3, 0.5f, 2.0f));
            valleys = std::pow(valleys, 2.0f) * 40.0f;

            // 8. Terracing effect for interesting plateaus
            float terracing = fbm(fx * 0.006f, fy * 0.006f, 2, 0.5f, 2.0f);
            float terraceSteps = std::floor(terracing * 8.0f) / 8.0f * 25.0f;

            // Combine all layers with artistic weights
            float finalHeight = continents * 0.6f // Base elevation
                                + mountains * 1.2f // Dramatic peaks (increased!)
                                + cliffs * 0.8f // Steep outcrops
                                + hills * 0.7f // Rolling landscape
                                + valleys * 0.3f // Carved valleys
                                + terraceSteps * 0.0f // Plateau effects
                                + details // Medium details
                                + micro; // Fine details

            // Add erosion simulation - makes mountains look more natural
            float erosion = fbm(fx * 0.005f, fy * 0.005f, 2, 0.5f, 2.0f);
            erosion = glm::clamp((erosion - 0.2f) / 0.6f, 0.0f, 1.0f);

            // Erode high areas more (weathering effect)
            float heightFactor = glm::clamp(finalHeight / 200.0f, 0.0f, 1.0f);
            erosion = glm::mix(erosion, erosion * 0.7f, heightFactor);

            finalHeight *= (0.75f + erosion * 0.5f);

            // Apply height multiplier and clamp
            finalHeight *= terrainHeightMultiplier;
            finalHeight = glm::clamp(finalHeight, -30.0f, 400.0f * terrainHeightMultiplier);

            heights[y * width + x] = finalHeight;
        }
    }

    // Create heightmap texture for GPU
    std::vector<unsigned char> textureData(width * height);
    float minH = *std::min_element(heights.begin(), heights.end());
    float maxH = *std::max_element(heights.begin(), heights.end());
    float range = maxH - minH;

    for (int i = 0; i < width * height; i++) {
        float normalized = (heights[i] - minH) / range;
        textureData[i] = static_cast<unsigned char>(normalized * 255.0f);
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glGenTextures(1, &heightmapTexID);
    glBindTexture(GL_TEXTURE_2D, heightmapTexID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, textureData.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    std::cout << "Generated procedural terrain: " << width << "x" << height
            << " (height range: " << minH << " to " << maxH << ")" << std::endl;
}

void HeightMap::createChunksFromHeights() {
    const int CHUNK_SIZE = 128;
    int chunksX = (width + CHUNK_SIZE - 1) / CHUNK_SIZE;
    int chunksY = (height + CHUNK_SIZE - 1) / CHUNK_SIZE;

    chunks.reserve(chunksX * chunksY);

    for (int cy = 0; cy < chunksY; cy++) {
        for (int cx = 0; cx < chunksX; cx++) {
            TerrainChunk chunk;
            chunk.chunkPos = glm::vec2(cx, cy);

            int startX = cx * CHUNK_SIZE;
            int startY = cy * CHUNK_SIZE;
            int endX = std::min(startX + CHUNK_SIZE + 1, width);
            int endY = std::min(startY + CHUNK_SIZE + 1, height);

            for (int i = startY; i < endY; i++) {
                for (int j = startX; j < endX; j++) {
                    float y = heights[j + width * i];
                    glm::vec3 pos = glm::vec3(j - width / 2.0f, y, i - height / 2.0f);
                    glm::vec3 n = calcNormal(j, i);

                    float u = (float) j / (float) width;
                    float v = (float) i / (float) height;

                    glm::vec3 rightPos = glm::vec3(
                        j + 1 < endX ? (j + 1 - width / 2.0f) : pos.x,
                        j + 1 < endX ? getHeight(j + 1, i) : y,
                        pos.z
                    );
                    glm::vec3 upPos = glm::vec3(
                        pos.x,
                        i + 1 < endY ? getHeight(j, i + 1) : y,
                        i + 1 < endY ? (i + 1 - height / 2.0f) : pos.z
                    );

                    glm::vec3 right = rightPos - pos;
                    glm::vec3 up = upPos - pos;

                    glm::vec2 uvRight = glm::vec2(1.0f, 0.0f);
                    glm::vec2 uvUp = glm::vec2(0.0f, 1.0f);

                    glm::vec3 T = glm::normalize(right * uvUp.y - up * uvRight.x);
                    glm::vec3 B = glm::normalize(glm::cross(n, T));

                    chunk.vertices.push_back(pos.x);
                    chunk.vertices.push_back(pos.y);
                    chunk.vertices.push_back(pos.z);
                    chunk.vertices.push_back(n.x);
                    chunk.vertices.push_back(n.y);
                    chunk.vertices.push_back(n.z);
                    chunk.vertices.push_back(u);
                    chunk.vertices.push_back(v);
                    chunk.vertices.push_back(T.x);
                    chunk.vertices.push_back(T.y);
                    chunk.vertices.push_back(T.z);
                    chunk.vertices.push_back(B.x);
                    chunk.vertices.push_back(B.y);
                    chunk.vertices.push_back(B.z);
                }
            }

            unsigned widthChunk = (unsigned) (endX - startX);
            unsigned heightChunk = (unsigned) (endY - startY);

            for (unsigned i = 0; i < heightChunk - 1; i++) {
                for (unsigned j = 0; j < widthChunk; j++) {
                    chunk.indices.push_back(j + widthChunk * i);
                    chunk.indices.push_back(j + widthChunk * (i + 1));
                }
                chunk.indices.push_back(0xFFFFFFFFu);
            }

            chunk.numStrips = (int) heightChunk - 1;
            chunk.numTrisPerStrip = (int) widthChunk * 2 - 2;

            glGenVertexArrays(1, &chunk.VAO);
            glBindVertexArray(chunk.VAO);

            glGenBuffers(1, &chunk.VBO);
            glBindBuffer(GL_ARRAY_BUFFER, chunk.VBO);
            glBufferData(GL_ARRAY_BUFFER, chunk.vertices.size() * sizeof(float),
                         chunk.vertices.data(), GL_STATIC_DRAW);

            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *) 0);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *) (3 * sizeof(float)));
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *) (6 * sizeof(float)));
            glEnableVertexAttribArray(2);
            glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *) (8 * sizeof(float)));
            glEnableVertexAttribArray(3);
            glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void *) (11 * sizeof(float)));
            glEnableVertexAttribArray(4);

            glGenBuffers(1, &chunk.IBO);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk.IBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk.indices.size() * sizeof(unsigned),
                         chunk.indices.data(), GL_STATIC_DRAW);

            chunk.indexCount = static_cast<int>(chunk.indices.size());

            chunk.vertices.clear();
            chunk.vertices.shrink_to_fit();
            chunk.indices.clear();
            chunk.indices.shrink_to_fit();
            chunks.push_back(chunk);
        }
    }

    std::cout << "Created " << chunks.size() << " chunks" << std::endl;
}

// =========================================================================
// Getters
// =========================================================================

unsigned int HeightMap::getHeightmapTexID() const {
    return heightmapTexID;
}

glm::vec2 HeightMap::getTerrainScale() const {
    return glm::vec2((float) width, (float) height);
}

// =========================================================================
// Helper Methods
// =========================================================================

std::string HeightMap::getTexturePath(const std::string &dir, const std::string &name) const {
    std::string path = dir;
    if (!path.empty() && path.back() != '/' && path.back() != '\\') {
        path += "/";
    }
    return path + name;
}

unsigned int HeightMap::loadTexture(const std::string &path, bool required) const {
    // Check if file exists
    if (!std::filesystem::exists(path)) {
        if (required) {
            std::cerr << "ERROR::HEIGHTMAP::TEXTURE_NOT_FOUND: " << path << std::endl;
        }
        return 0;
    }

    unsigned int tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    int w, h, c;
    unsigned char *data = stbi_load(path.c_str(), &w, &h, &c, 0);
    if (data) {
        GLenum format = (c == 4) ? GL_RGBA : (c == 3) ? GL_RGB : (c == 1) ? GL_RED : GL_RGB;
        GLenum internalFormat = (c == 4) ? GL_RGBA : (c == 3) ? GL_RGB : (c == 1) ? GL_R8 : GL_RGB;

        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, w, h, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        GLfloat maxAniso = 0.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
        if (maxAniso > 0.0f) {
            glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
        }

        std::cout << "Loaded texture: " << path << " (" << w << "x" << h << ", " << c << " channels)" << std::endl;
    } else {
        std::cerr << "ERROR::HEIGHTMAP::TEXTURE_LOADING_FAILED: " << path << std::endl;
        glDeleteTextures(1, &tex);
        tex = 0;
    }
    stbi_image_free(data);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    return tex;
}

TerrainMaterial HeightMap::loadMaterial(const std::string &dir) const {
    TerrainMaterial mat;

    // Load required textures
    mat.albedoTex = loadTexture(getTexturePath(dir, "albedo.png"), true);
    mat.normalTex = loadTexture(getTexturePath(dir, "normal.png"), true);

    // Try to load ARM (combined)
    mat.armTex = loadTexture(getTexturePath(dir, "arm.png"), false);

    if (mat.armTex != 0) {
        // ARM found - use it
        mat.useARM = true;
        std::cout << "Material " << dir << ": using ARM texture" << std::endl;
    } else {
        // ARM not found - try to load separate textures
        mat.useARM = false;

        // Try different names for AO
        mat.aoTex = loadTexture(getTexturePath(dir, "ao.png"), false);
        if (mat.aoTex == 0) {
            mat.aoTex = loadTexture(getTexturePath(dir, "ambient_occlusion.png"), false);
        }
        if (mat.aoTex == 0) {
            mat.aoTex = loadTexture(getTexturePath(dir, "occlusion.png"), false);
        }

        // Roughness
        mat.roughnessTex = loadTexture(getTexturePath(dir, "roughness.png"), false);
        if (mat.roughnessTex == 0) {
            mat.roughnessTex = loadTexture(getTexturePath(dir, "rough.png"), false);
        }

        // Metallic
        mat.metallicTex = loadTexture(getTexturePath(dir, "metallic.png"), false);
        if (mat.metallicTex == 0) {
            mat.metallicTex = loadTexture(getTexturePath(dir, "metal.png"), false);
        }
        if (mat.metallicTex == 0) {
            mat.metallicTex = loadTexture(getTexturePath(dir, "metalness.png"), false);
        }

        std::cout << "Material " << dir << ": using separate textures"
                << " (AO:" << (mat.aoTex ? "yes" : "no")
                << ", Rough:" << (mat.roughnessTex ? "yes" : "no")
                << ", Metal:" << (mat.metallicTex ? "yes" : "no") << ")" << std::endl;
    }

    return mat;
}

void HeightMap::bindMaterial(const TerrainMaterial &mat, int startSlot, const std::string &prefix) const {
    // Albedo
    shader.setInt(prefix + "albedoMap", startSlot);
    glActiveTexture(GL_TEXTURE0 + startSlot);
    glBindTexture(GL_TEXTURE_2D, mat.albedoTex);

    // Normal
    shader.setInt(prefix + "normalMap", startSlot + 1);
    glActiveTexture(GL_TEXTURE0 + startSlot + 1);
    glBindTexture(GL_TEXTURE_2D, mat.normalTex);

    // Material type flag
    shader.setBool(prefix + "useARM", mat.useARM);

    if (mat.useARM) {
        // ARM combined
        shader.setInt(prefix + "armMap", startSlot + 2);
        glActiveTexture(GL_TEXTURE0 + startSlot + 2);
        glBindTexture(GL_TEXTURE_2D, mat.armTex);
    } else {
        // Separate textures
        shader.setInt(prefix + "aoMap", startSlot + 2);
        glActiveTexture(GL_TEXTURE0 + startSlot + 2);
        glBindTexture(GL_TEXTURE_2D, mat.aoTex);

        shader.setInt(prefix + "roughnessMap", startSlot + 3);
        glActiveTexture(GL_TEXTURE0 + startSlot + 3);
        glBindTexture(GL_TEXTURE_2D, mat.roughnessTex);

        shader.setInt(prefix + "metallicMap", startSlot + 4);
        glActiveTexture(GL_TEXTURE0 + startSlot + 4);
        glBindTexture(GL_TEXTURE_2D, mat.metallicTex);
    }
}

float HeightMap::getHeight(int x, int y) const {
    int cx = std::clamp(x, 0, width - 1);
    int cy = std::clamp(y, 0, height - 1);
    return heights[cy * width + cx];
}

float HeightMap::getHeightWorld(float xWorld, float zWorld) const {
    float xMap = xWorld + width / 2;
    float yMap = zWorld + height / 2;

    int x1 = (int) std::floor(xMap);
    int y1 = (int) std::floor(yMap);

    if (x1 < 0 || y1 < 0 || x1 >= width || y1 >= height - 1) {
        return getHeight((int) xMap, (int) yMap);
    }

    float x_frac = xMap - x1;
    float y_frac = yMap - y1;

    float h11 = getHeight(x1, y1);
    float h12 = getHeight(x1, y1 + 1);
    float h21 = getHeight(x1 + 1, y1);
    float h22 = getHeight(x1 + 1, y1 + 1);

    float h_top = h11 + (h21 - h11) * x_frac;
    float h_bottom = h12 + (h22 - h12) * x_frac;

    float final_height = h_top + (h_bottom - h_top) * y_frac;
    return final_height;
}

glm::vec3 HeightMap::calcNormal(int x, int y) const {
    float hL = getHeight(x - 1, y);
    float hR = getHeight(x + 1, y);
    float hD = getHeight(x, y - 1);
    float hU = getHeight(x, y + 1);
    return glm::normalize(glm::vec3(hL - hR, 2.0f, hD - hU));
}

// =========================================================================
// Constructor
// =========================================================================

HeightMap::HeightMap(const std::string &path, Shader &shader,
                     const std::string &dirGrass,
                     const std::string &dirRock,
                     bool procedural,
                     int procSize,
                     int seed,
                     float heightMultiplier)
    : shader(shader) {
    if (procedural) {
        // Generate procedural terrain
        generateProceduralTerrain(procSize, seed);
        createChunksFromHeights();
    } else {
        // Load from file (original code)
        stbi_set_flip_vertically_on_load(true);
        int nrChannels;
        unsigned char *data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
        if (!data) {
            std::cout << "Failed to load heightmap: " << path << std::endl;
            return;
        }

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glGenTextures(1, &heightmapTexID);
        glBindTexture(GL_TEXTURE_2D, heightmapTexID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        std::cout << "Loaded heightmap of size " << width << "x" << height << std::endl;

        float yScale = 256.0f / 256.0f;
        float yShift = 16.0f;
        unsigned bytePerPixel = nrChannels;

        heights.resize(width * height);
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                unsigned char *pixelOffset = data + (j + width * i) * bytePerPixel;
                unsigned char y = pixelOffset[0];
                heights[j + width * i] = (float) y * yScale - yShift;
            }
        }

        stbi_image_free(data);
        createChunksFromHeights();
    }

    // Load materials
    grassMaterial = loadMaterial(dirGrass);
    rockMaterial = loadMaterial(dirRock);
}

// =========================================================================
// Render
// =========================================================================
void HeightMap::render(const Camera &camera, const glm::mat4 &projection, const glm::mat4 &view) const {
    shader.use();

    glm::mat4 model = glm::mat4(1.0f);

    shader.setMat4("model", model);
    shader.setMat4("projection", projection);
    shader.setMat4("view", view);
    shader.setVec3("ViewPos", camera.Position);

    // Bind materials
    bindMaterial(grassMaterial, 0, "grass_");
    bindMaterial(rockMaterial, 5, "rock_");

    // INCREASED render distance for bigger terrains
    const float renderDistance = 400.0f; // Increased from 600
    const int CHUNK_SIZE = 128;

    glEnable(GL_PRIMITIVE_RESTART);
    glPrimitiveRestartIndex(0xFFFFFFFFu);

    for (const auto &chunk: chunks) {
        glm::vec3 chunkCenter = glm::vec3(
            chunk.chunkPos.x * CHUNK_SIZE - width / 2.0f + CHUNK_SIZE / 2.0f,
            0.0f,
            chunk.chunkPos.y * CHUNK_SIZE - height / 2.0f + CHUNK_SIZE / 2.0f
        );

        float dist = glm::distance(camera.Position, chunkCenter);
        if (dist > renderDistance)
            continue;

        glBindVertexArray(chunk.VAO);
        glDrawElements(GL_TRIANGLE_STRIP,
                       static_cast<GLsizei>(chunk.indexCount),
                       GL_UNSIGNED_INT,
                       nullptr);
        // if its broken then fix lol
        // for (unsigned strip = 0; strip < chunk.numStrips; strip++) {
        // glDrawElements(GL_TRIANGLE_STRIP,
        // chunk.numTrisPerStrip + 2,
        // GL_UNSIGNED_INT,
        // (void *) (sizeof(unsigned) * (chunk.numTrisPerStrip + 2) * strip));
        // }
    }

    glDisable(GL_PRIMITIVE_RESTART);
    glBindVertexArray(0);
}

HeightMap::~HeightMap() {
    for (auto &chunk: chunks) {
        if (chunk.VAO)
            glDeleteVertexArrays(1, &chunk.VAO);
        if (chunk.VBO)
            glDeleteBuffers(1, &chunk.VBO);
        if (chunk.IBO)
            glDeleteBuffers(1, &chunk.IBO);
    }

    if (grassMaterial.albedoTex) glDeleteTextures(1, &grassMaterial.albedoTex);
    if (grassMaterial.normalTex) glDeleteTextures(1, &grassMaterial.normalTex);
    if (grassMaterial.armTex) glDeleteTextures(1, &grassMaterial.armTex);
    if (grassMaterial.aoTex) glDeleteTextures(1, &grassMaterial.aoTex);
    if (grassMaterial.roughnessTex) glDeleteTextures(1, &grassMaterial.roughnessTex);
    if (grassMaterial.metallicTex) glDeleteTextures(1, &grassMaterial.metallicTex);

    // Delete rock material textures
    if (rockMaterial.albedoTex) glDeleteTextures(1, &rockMaterial.albedoTex);
    if (rockMaterial.normalTex) glDeleteTextures(1, &rockMaterial.normalTex);
    if (rockMaterial.armTex) glDeleteTextures(1, &rockMaterial.armTex);
    if (rockMaterial.aoTex) glDeleteTextures(1, &rockMaterial.aoTex);
    if (rockMaterial.roughnessTex) glDeleteTextures(1, &rockMaterial.roughnessTex);
    if (rockMaterial.metallicTex) glDeleteTextures(1, &rockMaterial.metallicTex);

    if (heightmapTexID) glDeleteTextures(1, &heightmapTexID);
}
