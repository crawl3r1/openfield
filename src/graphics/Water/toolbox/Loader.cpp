#include "Loader.h"

// ************************* PUBLIC METHODS *************************

RawModel Loader::loadToVAO(const std::vector<float>& positions,
                           const std::vector<float>& textureCoords,
                           const std::vector<float>& normals,
                           const std::vector<int>& indices) {
    GLuint vaoID = createVAO();
    bindIndicesBuffer(indices);
    storeDataInAttributeList(0, 3, positions);
    storeDataInAttributeList(1, 2, textureCoords);
    storeDataInAttributeList(2, 3, normals);
    unbindVAO();
    return RawModel(vaoID, indices.size());
}

RawModel Loader::loadToVAO(const std::vector<float>& positions, int dimensions) {
    GLuint vaoID = createVAO();
    this->storeDataInAttributeList(0, dimensions, positions);
    unbindVAO();
    return RawModel(vaoID, positions.size() / dimensions);
}

GLuint Loader::loadTexture(const std::string& fileName) {
    // В Java использовался SlickUtil/TextureLoader. В C++ требуется сторонняя библиотека (например, STB_image).
    // Мы будем использовать заглушку для получения данных, но вызовы OpenGL остаются прежними.

    // --- C++ Texture Loading Placeholder ---
    // 1. Загрузка данных текстуры
    TextureData data = decodeTextureFile("res/" + fileName + ".png");

    // 2. Создание текстуры OpenGL (Portable)
    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // 3. Загрузка данных в текстуру
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, data.getWidth(), data.getHeight(), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, data.getBuffer());

    // 4. Настройка мипмапов
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -0.4f);

    // 5. Запись ID для очистки
    textures.push_back(textureID);
    return textureID;
}

GLuint Loader::loadCubeMap(const std::vector<std::string>& textureFiles) {
    GLuint texID = 0;
    glGenTextures(1, &texID);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, texID);

    for (size_t i = 0; i < textureFiles.size(); i++) {
        TextureData data = decodeTextureFile("res/" + textureFiles[i] + ".png");

        // Загрузка данных для каждой стороны куба
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + (GLenum)i, 0, GL_RGBA,
                     data.getWidth(), data.getHeight(), 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, data.getBuffer());
    }

    // Параметры
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    textures.push_back(texID);
    return texID;
}

void Loader::cleanUp() {
    // Используем range-based for loop (стандарт C++)
    for (GLuint vao : vaos) {
        glDeleteVertexArrays(1, &vao);
    }
    for (GLuint vbo : vbos) {
        glDeleteBuffers(1, &vbo);
    }
    for (GLuint texture : textures) {
        glDeleteTextures(1, &texture);
    }
    // Очистка векторов
    vaos.clear();
    vbos.clear();
    textures.clear();
}

// ************************* PRIVATE/HELPER METHODS *************************

TextureData Loader::decodeTextureFile(const std::string& fileName) {
    int width, height, nrChannels;
    // Загрузка изображения. 4 означает, что мы просим 4 компонента (RGBA)
    unsigned char* data = stbi_load(fileName.c_str(), &width, &height, &nrChannels, 4);

    if (data) {
        // Успешная загрузка.
        // 1. Создаем вектор (или используем unique_ptr, как в оригинальном комментарии)
        // 2. Копируем данные из буфера stbi_load в наш контейнер (std::vector).

        // Размер буфера: ширина * высота * 4 байта (RGBA)
        size_t bufferSize = (size_t)width * height * 4;
        std::vector<unsigned char> buffer(data, data + bufferSize);

        // 3. Освобождаем память, выделенную stbi_load
        stbi_image_free(data);

        // 4. Возвращаем объект TextureData.
        // ПРИМЕЧАНИЕ: Предполагается, что TextureData имеет конструктор:
        // TextureData(std::vector<unsigned  char> data, intwidth, int height)
        return TextureData(std::move(buffer), width, height);

    } else {
        // Ошибка загрузки
        std::cerr << "Failed to load texture file: " << fileName << std::endl;
        std::cerr << "STB Error: " << stbi_failure_reason() << std::endl;

        // В случае ошибки, завершаем программу, как было в оригинале.
        exit(-1);
    }
}

GLuint Loader::createVAO() {
    GLuint vaoID;
    glGenVertexArrays(1, &vaoID);
    vaos.push_back(vaoID);
    glBindVertexArray(vaoID);
    return vaoID;
}

void Loader::storeDataInAttributeList(int attributeNumber, int coordinateSize, const std::vector<float>& data) {
    GLuint vboID;
    glGenBuffers(1, &vboID);
    vbos.push_back(vboID);
    glBindBuffer(GL_ARRAY_BUFFER, vboID);

    // В C++ мы передаем сырой указатель (data.data()) и размер в байтах.
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(attributeNumber, coordinateSize, GL_FLOAT, GL_FALSE, 0, (void*)0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Loader::unbindVAO() {
    glBindVertexArray(0);
}

void Loader::bindIndicesBuffer(const std::vector<int>& indices) {
    GLuint vboID;
    glGenBuffers(1, &vboID);
    vbos.push_back(vboID);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboID);

    // Передаем сырой указатель (data.data()) и размер в байтах.
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(int), indices.data(), GL_STATIC_DRAW);
}