#include "HeightMap.h"
// Добавляем GL/glew.h или ваш аналог, так как он используется в реализации
#include <GL/glew.h>

// =========================================================================
// 1. Реализация Геттеров
// =========================================================================

unsigned int HeightMap::getHeightmapTexID() const {
    return heightmapTexID;
}

glm::vec2 HeightMap::getTerrainScale() const {
    return glm::vec2((float)width, (float)height);
}

// =========================================================================
// 2. Реализация Вспомогательных Методов (Private)
// =========================================================================

std::string HeightMap::getTexturePath(const std::string &dir, const std::string &name) const {
    std::string path = dir;
    if (path.back() != '/' && path.back() != '\\') {
        path += "/";
    }
    return path + name;
}

unsigned int HeightMap::loadTexture(const std::string &path) const {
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
        GLenum format = (c == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        GLfloat maxAniso = 0.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
        if (maxAniso > 0.0f) glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
    } else {
        // Исходное сообщение об ошибке было изменено на std::cerr для соответствия лучшим практикам
        std::cerr << "ERROR::HEIGHTMAP::TEXTURE_LOADING_FAILED: " << path << std::endl;
    }
    stbi_image_free(data);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    return tex;
}

float HeightMap::getHeight(int x, int y) const {
    int cx = std::clamp(x, 0, width - 1);
    int cy = std::clamp(y, 0, height - 1);
    return heights[cy * width + cx];
}

glm::vec3 HeightMap::calcNormal(int x, int y) const {
    float hL = getHeight(x - 1, y);
    float hR = getHeight(x + 1, y);
    float hD = getHeight(x, y - 1);
    float hU = getHeight(x, y + 1);
    return glm::normalize(glm::vec3(hL - hR, 2.0f, hD - hU));
}

// =========================================================================
// 3. Реализация Конструктора
// =========================================================================

HeightMap::HeightMap(const std::string &path, Shader &shader,
                     const std::string &dirGrass,
                     const std::string &dirRock)
    : shader(shader) {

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

                    // !!! ВАШ ИСХОДНЫЙ КОД UV БЕЗ TILE_FACTOR !!!
                    float u = (float)j / (float)width;
                    float v = (float)i / (float)height;

                    // вычисляем направляющие для TBN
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
                    glm::vec2 uvUp    = glm::vec2(0.0f, 1.0f);

                    glm::vec3 T = glm::normalize(right * uvUp.y - up * uvRight.x);
                    glm::vec3 B = glm::normalize(glm::cross(n, T));

                    // ---- vertex layout (14 floats) ----
                    chunk.vertices.push_back(pos.x); chunk.vertices.push_back(pos.y); chunk.vertices.push_back(pos.z);
                    chunk.vertices.push_back(n.x);   chunk.vertices.push_back(n.y);   chunk.vertices.push_back(n.z);
                    chunk.vertices.push_back(u);     chunk.vertices.push_back(v);
                    chunk.vertices.push_back(T.x);   chunk.vertices.push_back(T.y);   chunk.vertices.push_back(T.z);
                    chunk.vertices.push_back(B.x);   chunk.vertices.push_back(B.y);   chunk.vertices.push_back(B.z);
                }
            }

            // ... (код генерации индексов и загрузки в GPU) ...

            unsigned widthChunk = (unsigned)(endX - startX);
            unsigned heightChunk = (unsigned)(endY - startY);

            for (unsigned i = 0; i < heightChunk - 1; i++) {
                for (unsigned j = 0; j < widthChunk; j++) {
                    chunk.indices.push_back(j + widthChunk * i);
                    chunk.indices.push_back(j + widthChunk * (i + 1));
                }
            }

            chunk.numStrips = (int)heightChunk - 1;
            chunk.numTrisPerStrip = (int)widthChunk * 2 - 2;

            glGenVertexArrays(1, &chunk.VAO);
            glBindVertexArray(chunk.VAO);

            glGenBuffers(1, &chunk.VBO);
            glBindBuffer(GL_ARRAY_BUFFER, chunk.VBO);
            glBufferData(GL_ARRAY_BUFFER, chunk.vertices.size() * sizeof(float),
                         chunk.vertices.data(), GL_STATIC_DRAW);

            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
            glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
            glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
            glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float))); glEnableVertexAttribArray(3);
            glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float))); glEnableVertexAttribArray(4);

            glGenBuffers(1, &chunk.IBO);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, chunk.IBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, chunk.indices.size() * sizeof(unsigned),
                         chunk.indices.data(), GL_STATIC_DRAW);

            chunks.push_back(chunk);
        }
    }

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    stbi_image_free(data);
    std::cout << "Created " << chunks.size() << " chunks" << std::endl;

    // ЗАГРУЗКА ДВУХ МАТЕРИАЛОВ ИЗ ДИРЕКТОРИЙ
    albedoTex = loadTexture(getTexturePath(dirGrass, "albedo.png"));
    normalTex = loadTexture(getTexturePath(dirGrass, "normal.png"));
    armTex    = loadTexture(getTexturePath(dirGrass, "arm.png"));

    albedoTexRock = loadTexture(getTexturePath(dirRock, "albedo.png"));
    normalTexRock = loadTexture(getTexturePath(dirRock, "normal.png"));
    armTexRock    = loadTexture(getTexturePath(dirRock, "arm.png"));
}

// =========================================================================
// 4. Реализация Метода Render
// =========================================================================

void HeightMap::render(const Camera &camera, const glm::mat4 &projection, const glm::mat4 &view) const {
    shader.use();

    glm::mat4 model = glm::mat4(1.0f);

    shader.setMat4("model", model);
    shader.setMat4("projection", projection);
    shader.setMat4("view", view);
    shader.setVec3("ViewPos", camera.Position);

    // УСТАНОВКА UNIFORMS И ПРИВЯЗКА ТЕКСТУР
    // Layer 1 (Grass)
    shader.setInt("albedoMap", 0);
    shader.setInt("normalMap", 1);
    shader.setInt("armMap", 2);

    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, albedoTex);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, normalTex);
    glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, armTex);

    // Layer 2 (Rock)
    shader.setInt("albedoMapRock", 3);
    shader.setInt("normalMapRock", 4);
    shader.setInt("armMapRock", 5);

    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, albedoTexRock);
    glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D, normalTexRock);
    glActiveTexture(GL_TEXTURE5); glBindTexture(GL_TEXTURE_2D, armTexRock);

    const float renderDistance = 800.0f;
    const int CHUNK_SIZE = 128;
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
        for (unsigned strip = 0; strip < chunk.numStrips; strip++) {
            glDrawElements(GL_TRIANGLE_STRIP,
                           chunk.numTrisPerStrip + 2,
                           GL_UNSIGNED_INT,
                           (void *) (sizeof(unsigned) * (chunk.numTrisPerStrip + 2) * strip));
        }
    }

    glBindVertexArray(0);
}

// =========================================================================
// 5. Реализация Деструктора
// =========================================================================

HeightMap::~HeightMap() {
    for (auto &chunk: chunks) {
        if (chunk.VAO) glDeleteVertexArrays(1, &chunk.VAO);
        if (chunk.VBO) glDeleteBuffers(1, &chunk.VBO);
        if (chunk.IBO) glDeleteBuffers(1, &chunk.IBO);
    }

    // Layer 1 (Grass)
    if (albedoTex) glDeleteTextures(1, &albedoTex);
    if (normalTex) glDeleteTextures(1, &normalTex);
    if (armTex) glDeleteTextures(1, &armTex);

    // Layer 2 (Rock)
    if (albedoTexRock) glDeleteTextures(1, &albedoTexRock);
    if (normalTexRock) glDeleteTextures(1, &normalTexRock);
    if (armTexRock) glDeleteTextures(1, &armTexRock);

    if (heightmapTexID) glDeleteTextures(1, &heightmapTexID);
}