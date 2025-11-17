#pragma once
#include "../core/Camera.h"
#include "Shader.h"

#include <vector>
#include <iostream>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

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
    HeightMap(const std::string &path, Shader &shader,
              const std::string &albedoPath,
              const std::string &normalPath,
              const std::string &armPath)
        : shader(shader)
    {
        stbi_set_flip_vertically_on_load(true);
        int nrChannels;
        unsigned char *data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
        if (!data) {
            std::cout << "Failed to load heightmap: " << path << std::endl;
            return;
        }

        std::cout << "Loaded heightmap of size " << width << "x" << height << std::endl;

        float yScale = 64.0f / 256.0f;
        float yShift = 16.0f;
        unsigned bytePerPixel = nrChannels;

        heights.resize(width * height);
        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                unsigned char *pixelOffset = data + (j + width * i) * bytePerPixel;
                unsigned char y = pixelOffset[0];
                heights[j + width * i] = (float)y * yScale - yShift;
            }
        }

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

                // --- Генерация вершин с TBN ---
                for (int i = startY; i < endY; i++) {
                    for (int j = startX; j < endX; j++) {
                        float y = heights[j + width * i];
                        glm::vec3 pos = glm::vec3(j - width / 2.0f, y, i - height / 2.0f);
                        glm::vec3 n = calcNormal(j, i);

                        // UV
                        float u = (float)j / width;
                        float v = (float)i / height;

                        // --- TBN: вычисляем по соседям ---
                        glm::vec3 rightPos = glm::vec3(
                            j + 1 < endX ? (j + 1 - width / 2.0f) : pos.x,
                            j + 1 < endX ? heights[j + 1 + width * i] : y,
                            pos.z
                        );
                        glm::vec3 upPos = glm::vec3(
                            pos.x,
                            i + 1 < endY ? heights[j + width * (i + 1)] : y,
                            i + 1 < endY ? (i + 1 - height / 2.0f) : pos.z
                        );

                        glm::vec3 right = rightPos - pos;
                        glm::vec3 up = upPos - pos;

                        glm::vec2 uvRight = glm::vec2(1.0f / width, 0.0f);
                        glm::vec2 uvUp = glm::vec2(0.0f, 1.0f / height);

                        glm::vec3 T = glm::normalize(right * uvUp.t - up * uvRight.t);
                        glm::vec3 B = glm::normalize(glm::cross(n, T));

                        // --- Заполняем вершину ---
                        chunk.vertices.push_back(pos.x);  // X
                        chunk.vertices.push_back(pos.y);  // Y
                        chunk.vertices.push_back(pos.z);  // Z
                        chunk.vertices.push_back(n.x);    // NX
                        chunk.vertices.push_back(n.y);    // NY
                        chunk.vertices.push_back(n.z);    // NZ
                        chunk.vertices.push_back(u);      // U
                        chunk.vertices.push_back(v);      // V
                        chunk.vertices.push_back(T.x);    // TX
                        chunk.vertices.push_back(T.y);    // TY
                        chunk.vertices.push_back(T.z);    // TZ
                        chunk.vertices.push_back(B.x);    // BX
                        chunk.vertices.push_back(B.y);    // BY
                        chunk.vertices.push_back(B.z);    // BZ
                    }
                }

                // --- Индексы ---
                for (unsigned i = 0; i < (endY - startY) - 1; i++) {
                    for (unsigned j = 0; j < (endX - startX); j++) {
                        for (unsigned k = 0; k < 2; k++) {
                            chunk.indices.push_back(j + (endX - startX) * (i + k));
                        }
                    }
                }

                chunk.numStrips = (endY - startY) - 1;
                chunk.numTrisPerStrip = ((endX - startX)) * 2 - 2;

                // --- VAO/VBO/IBO ---
                glGenVertexArrays(1, &chunk.VAO);
                glBindVertexArray(chunk.VAO);

                glGenBuffers(1, &chunk.VBO);
                glBindBuffer(GL_ARRAY_BUFFER, chunk.VBO);
                glBufferData(GL_ARRAY_BUFFER, chunk.vertices.size() * sizeof(float),
                             chunk.vertices.data(), GL_STATIC_DRAW);

                // layout(location = 0) pos
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0);
                glEnableVertexAttribArray(0);

                // layout(location = 1) normal
                glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float)));
                glEnableVertexAttribArray(1);

                // layout(location = 2) uv
                glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float)));
                glEnableVertexAttribArray(2);

                // layout(location = 3) tangent
                glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float)));
                glEnableVertexAttribArray(3);

                // layout(location = 4) bitangent
                glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float)));
                glEnableVertexAttribArray(4);

                glGenBuffers(1, &chunk.IBO);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk.IBO);
                glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk.indices.size() * sizeof(unsigned),
                             chunk.indices.data(), GL_STATIC_DRAW);

                chunks.push_back(chunk);
            }
        }

        stbi_image_free(data);
        std::cout << "Created " << chunks.size() << " chunks (" << chunksX << "x" << chunksY << ")" << std::endl;

        // --- PBR текстуры ---
        albedoTex = loadTexture(albedoPath);
        normalTex = loadTexture(normalPath);
        armTex    = loadTexture(armPath);

        std::cout << "PBR Terrain loaded: " << albedoPath << std::endl;
    }

    void render(const Camera &camera) const {
        shader.use();

        shader.setInt("albedoMap", 0);
        shader.setInt("normalMap", 1);
        shader.setInt("armMap", 2);
        shader.setVec3("ViewPos", camera.Position);
        float distToCenter = glm::distance(camera.Position, glm::vec3(width*0.5f, 0, height*0.5f));
        float lod = clamp(distToCenter / 300.0f, 0.0f, 1.0f);
        shader.setFloat("lod", lod);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, albedoTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, normalTex);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, armTex);

        const float renderDistance = 500.0f;
        const int CHUNK_SIZE = 128;

        for (const auto &chunk: chunks) {
            glm::vec3 chunkCenter = glm::vec3(
                chunk.chunkPos.x * CHUNK_SIZE - width / 2.0f + CHUNK_SIZE / 2.0f,
                0.0f,
                chunk.chunkPos.y * CHUNK_SIZE - height / 2.0f + CHUNK_SIZE / 2.0f
            );

            float dist = glm::distance(camera.Position, chunkCenter);
            if (dist > renderDistance) continue;

            glBindVertexArray(chunk.VAO);
            for (unsigned strip = 0; strip < chunk.numStrips; strip++) {
                glDrawElements(GL_TRIANGLE_STRIP,
                               chunk.numTrisPerStrip + 2,
                               GL_UNSIGNED_INT,
                               (void*)(sizeof(unsigned) * (chunk.numTrisPerStrip + 2) * strip));
            }
        }
    }

    ~HeightMap() {
        for (auto &chunk: chunks) {
            glDeleteVertexArrays(1, &chunk.VAO);
            glDeleteBuffers(1, &chunk.VBO);
            glDeleteBuffers(1, &chunk.IBO);
        }
        glDeleteTextures(1, &albedoTex);
        glDeleteTextures(1, &normalTex);
        glDeleteTextures(1, &armTex);
    }

private:
    int width = 0, height = 0;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
    std::vector<float> heights;
    unsigned int albedoTex = 0, normalTex = 0, armTex = 0;

    glm::vec3 calcNormal(int x, int y) const {
        float hL = getHeight(x - 1, y);
        float hR = getHeight(x + 1, y);
        float hD = getHeight(x, y - 1);
        float hU = getHeight(x, y + 1);
        glm::vec3 n = glm::normalize(glm::vec3(hL - hR, 2.0f, hD - hU));
        return n;
    }

    float getHeight(int x, int y) const {
        if (x < 0 || x >= width || y < 0 || y >= height)
            return 0.0f;
        return heights[y * width + x];
    }

    unsigned int loadTexture(const std::string &path) const {
        unsigned int tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        int tw, th, tc;
        unsigned char *texData = stbi_load(path.c_str(), &tw, &th, &tc, 0);
        if (texData) {
            GLenum format = (tc == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, tw, th, 0, format, GL_UNSIGNED_BYTE, texData);
            glGenerateMipmap(GL_TEXTURE_2D);
            // --- ANISOTROPIC FILTERING ---
            GLfloat maxAniso = 0.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
            if (maxAniso > 0.0f) {
                glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
            }
            std::cout << "Loaded texture: " << path << std::endl;
        } else {
            std::cout << "Failed to load texture: " << path << std::endl;
        }
        stbi_image_free(texData);
        return tex;
    }
};