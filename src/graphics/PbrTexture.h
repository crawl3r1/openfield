#ifndef PBRTEXTURE_H
#define PBRTEXTURE_H
#pragma once
#include <string>
#include "Shader.h"
#include "Texture.h"

class PbrTexture {
public:
    unsigned int albedoMap;
    unsigned int normalMap;
    unsigned int metallicMap;
    unsigned int roughnessMap;
    unsigned int aoMap;

    explicit PbrTexture(const std::string& folder);
    void applyToShader(Shader& shader, int startUnit = 0) const;
};



#endif //PBRTEXTURE_H
