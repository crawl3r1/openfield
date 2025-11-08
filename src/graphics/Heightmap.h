#pragma once
#include "../core/Window.h"
#include "../core/Input.h"
#include "../core/Camera.h"
#include "Renderer.h"
#include "Model.h"
#include "Shader.h"

#include <vector>
#include <iostream>
#include <stb_image.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class HeightMap {
public:
    HeightMap(const std::string& path, Shader& shader)
        : shader(shader)
    {
        stbi_set_flip_vertically_on_load(true);
        int nrChannels;
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
        if (!data) {
            std::cout << "Failed to load texture" << std::endl;
            return;
        }
        std::cout << "Loaded heightmap of size " << width << "x" << height << std::endl;

        float yScale = 64.0f / 256.0f;
        float yShift = 16.0f;
        int rez = 1;
        unsigned bytePerPixel = nrChannels;

        for (int i = 0; i < height; i++) {
            for (int j = 0; j < width; j++) {
                unsigned char* pixelOffset = data + (j + width * i) * bytePerPixel;
                unsigned char y = pixelOffset[0];

                vertices.push_back(-height / 2.0f + height * i / (float)height);
                vertices.push_back((int)y * yScale - yShift);
                vertices.push_back(-width / 2.0f + width * j / (float)width);
            }
        }
        std::cout << "Loaded " << vertices.size() / 3 << " vertices" << std::endl;
        stbi_image_free(data);

        for (unsigned i = 0; i < height - 1; i += rez) {
            for (unsigned j = 0; j < width; j += rez) {
                for (unsigned k = 0; k < 2; k++) {
                    indices.push_back(j + width * (i + k * rez));
                }
            }
        }
        std::cout << "Loaded " << indices.size() << " indices" << std::endl;

        numStrips = (height - 1) / rez;
        numTrisPerStrip = (width / rez) * 2 - 2;
        std::cout << "Created lattice of " << numStrips << " strips with " << numTrisPerStrip << " triangles each" << std::endl;
        std::cout << "Created " << numStrips * numTrisPerStrip << " triangles total" << std::endl;

        glGenVertexArrays(1, &terrainVAO);
        glBindVertexArray(terrainVAO);

        glGenBuffers(1, &terrainVBO);
        glBindBuffer(GL_ARRAY_BUFFER, terrainVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        glGenBuffers(1, &terrainIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, terrainIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_STATIC_DRAW);
    }

    void render() const {
        shader.use();
        glBindVertexArray(terrainVAO);
        for (unsigned strip = 0; strip < numStrips; strip++) {
            glDrawElements(GL_TRIANGLE_STRIP,
                           numTrisPerStrip + 2,
                           GL_UNSIGNED_INT,
                           (void*)(sizeof(unsigned) * (numTrisPerStrip + 2) * strip));
        }
    }

    ~HeightMap() {
        glDeleteVertexArrays(1, &terrainVAO);
        glDeleteBuffers(1, &terrainVBO);
        glDeleteBuffers(1, &terrainIBO);
    }

private:
    int width, height;
    unsigned int terrainVAO, terrainVBO, terrainIBO;
    std::vector<float> vertices;
    std::vector<unsigned> indices;
    int numStrips, numTrisPerStrip;
    Shader& shader;
};
