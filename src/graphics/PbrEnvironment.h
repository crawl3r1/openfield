#ifndef PBRENVIRONMENT_H
#define PBRENVIRONMENT_H
#pragma once
#include "GL/glew.h"
#include <string>
#include "Shader.h"

class PbrEnvironment {
public:
    PbrEnvironment(const std::string &hdrPath);
    ~PbrEnvironment();

    void applyToShader(Shader& shader, int startUnit = 10) const;
    void renderSkybox(Shader& shader) const;

    unsigned int getEnvCubemap() const { return envCubemap; }
    unsigned int getIrradianceMap() const { return irradianceMap; }
    unsigned int getPrefilterMap() const { return prefilterMap; }
    unsigned int getBrdfLUT() const { return brdfLUTTexture; }

private:
    unsigned int hdrTexture = 0;
    unsigned int envCubemap = 0;
    unsigned int irradianceMap = 0;
    unsigned int prefilterMap = 0;
    unsigned int brdfLUTTexture = 0;
    unsigned int captureFBO = 0, captureRBO = 0;
    unsigned int cubeVAO = 0, cubeVBO = 0;

    void loadHDRTexture(const std::string &path);
    void createCaptureBuffers();
    void createEnvCubemap(Shader& equirectToCubemapShader);
    void createIrradianceMap(Shader& irradianceShader);
    void createPrefilterMap(Shader& prefilterShader);
    void createBRDFLut(Shader& brdfShader);

    void renderCube();
};



#endif //PBRENVIRONMENT_H
