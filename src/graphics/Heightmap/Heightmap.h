#pragma once
#include "../../core/Camera.h"
#include "../tools/Shader.h"

#include <vector>
#include <iostream>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm> // для std::min, std::clamp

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

        // Убедимся, что выравнивание байтов установлено правильно (важно для 1-канальных текстур)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // <<< НОВАЯ ТЕКСТУРА ДЛЯ WATER CLIP >>>
        glGenTextures(1, &heightmapTexID);
        glBindTexture(GL_TEXTURE_2D, heightmapTexID);
        // одноканальная текстура (R8)
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, data);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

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

                // собираем вершины чанка
                for (int i = startY; i < endY; i++) {
                    for (int j = startX; j < endX; j++) {
                        float y = heights[j + width * i];
                        glm::vec3 pos = glm::vec3(j - width / 2.0f, y, i - height / 2.0f);
                        glm::vec3 n = calcNormal(j, i);

                        float u = (float)j / (float)width;
                        float v = (float)i / (float)height;

                        // вычисляем направляющие для TBN
                        glm::vec3 rightPos = glm::vec3(
                            j + 1 < endX ? (j + 1 - width / 2.0f) : pos.x,
                            j + 1 < endX ? heights[(j + 1) + width * i] : y,
                            pos.z
                        );
                        glm::vec3 upPos = glm::vec3(
                            pos.x,
                            i + 1 < endY ? heights[j + width * (i + 1)] : y,
                            i + 1 < endY ? (i + 1 - height / 2.0f) : pos.z
                        );

                        glm::vec3 right = rightPos - pos;
                        glm::vec3 up = upPos - pos;

                        glm::vec2 uvRight = glm::vec2(1.0f / (float)width, 0.0f);
                        glm::vec2 uvUp    = glm::vec2(0.0f, 1.0f / (float)height);

                        // ! Исправлено: используем .y и .x вместо несуществующих .t
                        glm::vec3 T = glm::normalize(right * uvUp.y - up * uvRight.x);
                        glm::vec3 B = glm::normalize(glm::cross(n, T));

                        // ---- vertex layout (14 floats) ----
                        chunk.vertices.push_back(pos.x); // 0
                        chunk.vertices.push_back(pos.y); // 1
                        chunk.vertices.push_back(pos.z); // 2
                        chunk.vertices.push_back(n.x);   // 3
                        chunk.vertices.push_back(n.y);   // 4
                        chunk.vertices.push_back(n.z);   // 5
                        chunk.vertices.push_back(u);     // 6
                        chunk.vertices.push_back(v);     // 7
                        chunk.vertices.push_back(T.x);   // 8
                        chunk.vertices.push_back(T.y);   // 9
                        chunk.vertices.push_back(T.z);   //10
                        chunk.vertices.push_back(B.x);   //11
                        chunk.vertices.push_back(B.y);   //12
                        chunk.vertices.push_back(B.z);   //13
                    }
                }

                // генерируем индексы для треугольной полосы (triangle strip) по строкам
                unsigned widthChunk = (unsigned)(endX - startX);
                unsigned heightChunk = (unsigned)(endY - startY);

                // для каждой полосы (между строками) добавляем widthChunk * 2 индексов
                for (unsigned i = 0; i < heightChunk - 1; i++) {
                    for (unsigned j = 0; j < widthChunk; j++) {
                        // вершина из строки i
                        chunk.indices.push_back(j + widthChunk * i);
                        // вершина из строки i+1
                        chunk.indices.push_back(j + widthChunk * (i + 1));
                    }
                }

                // совместимость с рендером: ранее в render() делалось draw с count = numTrisPerStrip + 2
                // чтобы итоговое количество элементов для draw = widthChunk * 2
                chunk.numStrips = (int)heightChunk - 1;
                chunk.numTrisPerStrip = (int)widthChunk * 2 - 2;

                // Загрузка в GPU
                glGenVertexArrays(1, &chunk.VAO);
                glBindVertexArray(chunk.VAO);

                glGenBuffers(1, &chunk.VBO);
                glBindBuffer(GL_ARRAY_BUFFER, chunk.VBO);
                glBufferData(GL_ARRAY_BUFFER, chunk.vertices.size() * sizeof(float),
                             chunk.vertices.data(), GL_STATIC_DRAW);

                // layout: 0 pos(3), 1 normal(3), 2 tex(2), 3 T(3), 4 B(3)
                glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0);
                glEnableVertexAttribArray(0);
                glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float)));
                glEnableVertexAttribArray(1);
                glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float)));
                glEnableVertexAttribArray(2);
                glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float)));
                glEnableVertexAttribArray(3);
                glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float)));
                glEnableVertexAttribArray(4);

                glGenBuffers(1, &chunk.IBO);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk.IBO);
                glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk.indices.size() * sizeof(unsigned),
                             chunk.indices.data(), GL_STATIC_DRAW);

                chunks.push_back(chunk);
            }
        }

        // Восстановим выравнивание по умолчанию (4)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        stbi_image_free(data);
        std::cout << "Created " << chunks.size() << " chunks" << std::endl;

        albedoTex = loadTexture(albedoPath);
        normalTex = loadTexture(normalPath);
        armTex    = loadTexture(armPath);
    }

    // Новая сигнатура: принимает projection и view, чтобы точно установить униформы в shader этого HeightMap
    void render(const Camera &camera, const glm::mat4 &projection, const glm::mat4 &view) const {
        shader.use();

        glm::mat4 model = glm::mat4(1.0f);

        shader.setMat4("model", model);
        shader.setMat4("projection", projection);
        shader.setMat4("view", view);

        shader.setVec3("ViewPos", camera.Position);

        shader.setInt("albedoMap", 0);
        shader.setInt("normalMap", 1);
        shader.setInt("armMap", 2);

        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, albedoTex);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, normalTex);
        glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, armTex);

        const float renderDistance = 800.0f;  // подкрути сам
        const int CHUNK_SIZE = 128;
        for (const auto &chunk : chunks) {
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
                               (void*)(sizeof(unsigned) * (chunk.numTrisPerStrip + 2) * strip));
            }
        }

        glBindVertexArray(0);
    }


    ~HeightMap() {
        for (auto &chunk : chunks) {
            if (chunk.VAO) glDeleteVertexArrays(1, &chunk.VAO);
            if (chunk.VBO) glDeleteBuffers(1, &chunk.VBO);
            if (chunk.IBO) glDeleteBuffers(1, &chunk.IBO);
        }
        if (albedoTex) glDeleteTextures(1, &albedoTex);
        if (normalTex) glDeleteTextures(1, &normalTex);
        if (armTex) glDeleteTextures(1, &armTex);
        if (heightmapTexID) glDeleteTextures(1, &heightmapTexID);
    }

    // <<< ГЕТТЕРЫ ДЛЯ ВОДЫ >>>
    unsigned int getHeightmapTexID() const { return heightmapTexID; }
    glm::vec2 getTerrainScale() const { return glm::vec2((float)width, (float)height); }

private:
    int width = 0, height = 0;
    Shader &shader;
    std::vector<TerrainChunk> chunks;
    std::vector<float> heights;
    unsigned int albedoTex = 0, normalTex = 0, armTex = 0;
    unsigned int heightmapTexID = 0;   // <<< НОВАЯ ТЕКСТУРА >>>

    glm::vec3 calcNormal(int x, int y) const {
        float hL = getHeight(x - 1, y);
        float hR = getHeight(x + 1, y);
        float hD = getHeight(x, y - 1);
        float hU = getHeight(x, y + 1);
        return glm::normalize(glm::vec3(hL - hR, 2.0f, hD - hU));
    }

    float getHeight(int x, int y) const {
        // Клэмпим координаты к границам — исключаем возврат 0.0 за пределами,
        // что могло давать артефакты на краю карты.
        int cx = std::clamp(x, 0, width - 1);
        int cy = std::clamp(y, 0, height - 1);
        return heights[cy * width + cx];
    }

    unsigned int loadTexture(const std::string &path) const {
        unsigned int tex;
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Установим выравнивание для подстраховки (в loadTexture используем 1,
        // иначе RGB ширина не кратна 4 может поломать загрузку)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        int w, h, c;
        unsigned char* data = stbi_load(path.c_str(), &w, &h, &c, 0);
        if (data) {
            GLenum format = (c == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
            GLfloat maxAniso = 0.0f;
            glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
            if (maxAniso > 0.0f) glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
        }
        stbi_image_free(data);

        // Восстанавливаем стандартное выравнивание (4)
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        return tex;
    }
};
