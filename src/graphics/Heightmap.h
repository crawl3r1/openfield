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
    HeightMap(const std::string &path, Shader &shader)
        : shader(shader) {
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

                // Вершины
                for (int i = startY; i < endY; i++) {
                    for (int j = startX; j < endX; j++) {
                        unsigned char *pixelOffset = data + (j + width * i) * bytePerPixel;
                        unsigned char y = pixelOffset[0];

                        chunk.vertices.push_back(j - width / 2.0f); // X
                        chunk.vertices.push_back((int) y * yScale - yShift); // Y
                        chunk.vertices.push_back(i - height / 2.0f); // Z
                    }
                }

                // Индексы (triangle strips)
                for (unsigned i = 0; i < (endY - startY) - 1; i++) {
                    for (unsigned j = 0; j < (endX - startX); j++) {
                        for (unsigned k = 0; k < 2; k++) {
                            chunk.indices.push_back(j + (endX - startX) * (i + k));
                        }
                    }
                }

                chunk.numStrips = (endY - startY) - 1;
                chunk.numTrisPerStrip = ((endX - startX)) * 2 - 2;

                // OpenGL объекты
                glGenVertexArrays(1, &chunk.VAO);
                glBindVertexArray(chunk.VAO);

                glGenBuffers(1, &chunk.VBO);
                glBindBuffer(GL_ARRAY_BUFFER, chunk.VBO);
                glBufferData(GL_ARRAY_BUFFER, chunk.vertices.size() * sizeof(float), chunk.vertices.data(),
                             GL_STATIC_DRAW);

                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *) 0);
                glEnableVertexAttribArray(0);

                glGenBuffers(1, &chunk.IBO);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk.IBO);
                glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk.indices.size() * sizeof(unsigned), chunk.indices.data(),
                             GL_STATIC_DRAW);

                chunks.push_back(chunk);
            }
        }

        stbi_image_free(data);

        std::cout << "Created " << chunks.size() << " chunks (" << chunksX << "x" << chunksY << ")" << std::endl;
    }

    void render(const Camera &camera) const {
        shader.use();

        const float renderDistance = 500.0f;
        const int CHUNK_SIZE = 128;

        for (const auto &chunk: chunks) {
            // Центр чанка теперь по центру его координат
            glm::vec3 chunkCenter = glm::vec3(
                chunk.chunkPos.x * CHUNK_SIZE - width / 2.0f + CHUNK_SIZE / 2.0f,
                0.0f,
                chunk.chunkPos.y * CHUNK_SIZE - height / 2.0f + CHUNK_SIZE / 2.0f
            );

            float dist = glm::distance(camera.Position, chunkCenter);
            if (dist > renderDistance)
                continue;

            glBindVertexArray(chunk.VAO);
            for (unsigned strip = 0; strip < chunk.numStrips; strip++) {
                glDrawElements(GL_TRIANGLE_STRIP,
                               chunk.numTrisPerStrip + 2,
                               GL_UNSIGNED_INT,
                               (void *) (sizeof(unsigned) * (chunk.numTrisPerStrip + 2) * strip));
            }
        }
    }

    ~HeightMap() {
        for (auto &chunk: chunks) {
            glDeleteVertexArrays(1, &chunk.VAO);
            glDeleteBuffers(1, &chunk.VBO);
            glDeleteBuffers(1, &chunk.IBO);
        }
    }

private:
    int width = 0, height = 0;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
};
