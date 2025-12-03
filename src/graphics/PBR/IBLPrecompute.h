#ifndef IBLPRECOMPUTE_H
#define IBLPRECOMPUTE_H
#pragma once
#include "GL/glew.h"
#include "glm/glm.hpp"
#include "../tools/Shader.h"
#include <string>

class IBLPrecompute {
public:
    IBLPrecompute();
    ~IBLPrecompute();
    void init(const std::string &hdrPath);
    void bindMaps(Shader &shader) const;
    unsigned int getEnvCubemap() const { return envCubemap; }

private:
    unsigned int envCubemap;
    unsigned int irradianceMap;
    unsigned int prefilterMap;
    unsigned int brdfLUT;

    unsigned int captureFBO = 0;
    unsigned int captureRBO = 0;

    Shader equirectToCubemap;
    Shader irradianceShader;
    Shader prefilterShader;
    Shader brdfShader;

    unsigned int cubeVAO = 0, cubeVBO = 0;
    unsigned int quadVAO = 0, quadVBO = 0;

    void resetViewport();

    void setupCube();
    void setupQuad();
    void renderCube();
    void renderQuad();

    void generateCubemapFromHDR(const std::string& hdrPath);
    void generateIrradianceMap();
    void generatePrefilterMap();
    void generateBRDFIntegrationMap();
};


#endif //IBLPRECOMPUTE_H
