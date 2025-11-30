#ifndef LOADER_H
#define LOADER_H

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <memory> // Для unique_ptr, который может заменить ByteBuffer
#include <GL/glew.h>
#include "stb_image.h"

// Предполагаем, что эти классы определены (RawModel, TextureData)
#include "RawModel.h"
#include "TextureData.h"

class Loader {
private:
    std::vector<GLuint> vaos;
    std::vector<GLuint> vbos;
    std::vector<GLuint> textures;

    // Вспомогательный метод для декодирования PNG (непереносимый код из Java)
    // Здесь требуется библиотека C++, например, stb_image.h.
    // Данная реализация - это заглушка, фокусирующаяся на интерфейсе.
    TextureData decodeTextureFile(const std::string& fileName);

    GLuint createVAO();
    void unbindVAO();

    // В C++ нам не нужны отдельные методы для IntBuffer/FloatBuffer.
    // Мы можем напрямую использовать указатель на данные из std::vector.
    void storeDataInAttributeList(int attributeNumber, int coordinateSize, const std::vector<float>& data);
    void bindIndicesBuffer(const std::vector<int>& indices);

public:
    Loader() = default;

    // В C++ массивы передаются как const std::vector<T>& для безопасности и эффективности.
    RawModel loadToVAO(const std::vector<float>& positions,
                       const std::vector<float>& textureCoords,
                       const std::vector<float>& normals,
                       const std::vector<int>& indices);

    RawModel loadToVAO(const std::vector<float>& positions, int dimensions);

    GLuint loadTexture(const std::string& fileName);
    GLuint loadCubeMap(const std::vector<std::string>& textureFiles);

    void cleanUp();
};

#endif // LOADER_H