#ifndef LOADER_H
#define LOADER_H

#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <memory>
#include <GL/glew.h>
#include "stb_image.h"

#include "RawModel.h"
#include "TextureData.h"

class Loader {
private:
    std::vector<GLuint> vaos;
    std::vector<GLuint> vbos;
    std::vector<GLuint> textures;
    TextureData decodeTextureFile(const std::string& fileName);

    GLuint createVAO();
    void unbindVAO();

    void storeDataInAttributeList(int attributeNumber, int coordinateSize, const std::vector<float>& data);
    void bindIndicesBuffer(const std::vector<int>& indices);

public:
    Loader() = default;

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