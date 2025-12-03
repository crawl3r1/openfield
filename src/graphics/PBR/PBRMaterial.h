#ifndef PBRMATERIAL_H
#define PBRMATERIAL_H
#pragma once
#include <string>
#include <GL/glew.h>
#include "../tools/Texture.h"
#include "../tools/Shader.h"

struct PBRMaterial {
    unsigned int albedo = 0;
    unsigned int normal = 0;
    unsigned int metallic = 0;
    unsigned int roughness = 0;
    unsigned int ao = 0;

    static PBRMaterial fromFolder(const std::string& folderPath);
    void bind(Shader& shader, int startSlot = 0) const;
    void cleanup();
};

#endif //PBRMATERIAL_H
