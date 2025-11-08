#include "Terrain.h"

#include "stb_image.h"

Terrain::Terrain(const std::string &heightmapPath, float heightScale, float sizeScale)
    : VAO(0), VBO(0), EBO(0), width(0), height(0) {
    generateMesh(heightmapPath, sizeScale, sizeScale);
    loadTexture(heightmapPath);
}

Terrain::~Terrain() {
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
}

void Terrain::generateMesh(const std::string &path, float heightScale, float sizeScale) {
    int nrComponents;
    unsigned char *data = stbi_load(path.c_str(), &width, &height, &nrComponents, 0);
    if (!data) {
        std::cerr << "Failed to load heightmap: " << path << std::endl;
        return;
    }

    heights.resize(width * height);

    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {
            float h = data[z * width + x] / 255.0f;
            heights[z * width + x] = h * heightScale;
        }
    }
    stbi_image_free(data);

    struct Vertex {
        glm::vec3 pos;
        glm::vec3 normal;
        glm::vec2 uv;
    };

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {
            Vertex v{};
            v.pos = glm::vec3(x * sizeScale, heights[z * width + x], z * sizeScale);
            v.uv = glm::vec2((float) x / width, (float) z / height);
            v.normal = glm::vec3(0.0f, 1.0f, 0.0f);
            vertices.push_back(v);
        }
    }

    for (int z = 0; z < height - 1; z++) {
        for (int x = 0; x < width - 1; x++) {
            unsigned int i0 = z * width + x;
            unsigned int i1 = i0 + 1;
            unsigned int i2 = i0 + width;
            unsigned int i3 = i2 + 1;

            indices.push_back(i0); indices.push_back(i2); indices.push_back(i1);
            indices.push_back(i1); indices.push_back(i2); indices.push_back(i3);
        }
    }


    for (int z = 1; z < height - 1; z++) {
        for (int x = 1; x < width - 1; x++) {
            float hL = heights[z * width + (x - 1)];
            float hR = heights[z * width + (x + 1)];
            float hD = heights[(z - 1) * width + x];
            float hU = heights[(z + 1) * width + x];

            glm::vec3 normal = glm::normalize(glm::vec3(hL - hR, 2.0f, hD - hU));
            vertices[z * width + x].normal = normal;
        }
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    std::cout << "Heightmap loaded: " << width << "x" << height << std::endl;
}

void Terrain::loadTexture(const std::string &path) {
    int nrChannels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
    if (!data) {
        std::cout << "Failed to load terrain texture: " << path << std::endl;
        return;
    }
    glGenTextures(1, &terrainTexture);
    glBindTexture(GL_TEXTURE_2D, terrainTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = (nrChannels == 3) ? GL_RGB : GL_RGBA;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(data);
}

void Terrain::Draw(Shader &shader, Camera &camera) {
    shader.use();
    glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), 16.0f/9.0f, 0.1f, 500.0f);
    glm::mat4 view = camera.GetViewMatrix();
    glm::mat4 model = glm::mat4(1.0f);

    shader.setMat4("projection", projection);
    shader.setMat4("view", view);
    shader.setMat4("model", model);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, terrainTexture);
    shader.setInt("material.diffuse", 0);

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, width * height * 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

float Terrain::getHeight(int x, int z) const {
    if (x < 0 || z < 0 || x >= width || z >= height) return 0.0f;
    return heights[z * width + x];
}
