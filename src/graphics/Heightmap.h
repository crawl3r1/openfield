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
              const std::string &grassTexPath,
              const std::string &rockTexPath,
              const std::string &snowTexPath)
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

                for (int i = startY; i < endY; i++) {
                    for (int j = startX; j < endX; j++) {
                        float y = heights[j + width * i];
                        glm::vec3 n = calcNormal(j, i);

                        chunk.vertices.push_back(j - width / 2.0f);  // X
                        chunk.vertices.push_back(y);                 // Y
                        chunk.vertices.push_back(i - height / 2.0f); // Z
                        chunk.vertices.push_back(n.x);               // NX
                        chunk.vertices.push_back(n.y);               // NY
                        chunk.vertices.push_back(n.z);               // NZ
                        chunk.vertices.push_back((float)j / width);  // U
                        chunk.vertices.push_back((float)i / height); // V
                    }
                }

                for (unsigned i = 0; i < (endY - startY) - 1; i++) {
                    for (unsigned j = 0; j < (endX - startX); j++) {
                        for (unsigned k = 0; k < 2; k++) {
                            chunk.indices.push_back(j + (endX - startX) * (i + k));
                        }
                    }
                }

                chunk.numStrips = (endY - startY) - 1;
                chunk.numTrisPerStrip = ((endX - startX)) * 2 - 2;

                glGenVertexArrays(1, &chunk.VAO);
                glBindVertexArray(chunk.VAO);

                glGenBuffers(1, &chunk.VBO);
                glBindBuffer(GL_ARRAY_BUFFER, chunk.VBO);
                glBufferData(GL_ARRAY_BUFFER, chunk.vertices.size() * sizeof(float),
                             chunk.vertices.data(), GL_STATIC_DRAW);

                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
                glEnableVertexAttribArray(0);

                glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
                glEnableVertexAttribArray(1);

                glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
                glEnableVertexAttribArray(2);

                glGenBuffers(1, &chunk.IBO);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk.IBO);
                glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk.indices.size() * sizeof(unsigned),
                             chunk.indices.data(), GL_STATIC_DRAW);

                chunks.push_back(chunk);
            }
        }

        stbi_image_free(data);
        std::cout << "Created " << chunks.size() << " chunks (" << chunksX << "x" << chunksY << ")" << std::endl;

        grassTex = loadTexture(grassTexPath);
        rockTex  = loadTexture(rockTexPath);
        snowTex  = loadTexture(snowTexPath);
    }

    void render(const Camera &camera) const {
        shader.use();

        shader.setInt("texGrass", 0);
        shader.setInt("texRock", 1);
        shader.setInt("texSnow", 2);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grassTex);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, rockTex);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, snowTex);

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
        glDeleteTextures(1, &grassTex);
        glDeleteTextures(1, &rockTex);
        glDeleteTextures(1, &snowTex);
    }

private:
    int width = 0, height = 0;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
    std::vector<float> heights;
    unsigned int grassTex = 0, rockTex = 0, snowTex = 0;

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
            std::cout << "Loaded texture: " << path << std::endl;
        } else {
            std::cout << "Failed to load texture: " << path << std::endl;
        }
        stbi_image_free(texData);
        return tex;
    }
};
