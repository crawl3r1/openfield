#include <GL/glew.h>
#include "PbrTexture.h"
#include "stb_image.h"
#include <iostream>

PbrTexture::PbrTexture(const std::string &folder) {
    albedoMap = TextureLoader::loadTexture(folder + "/albedo.png");
    normalMap = TextureLoader::loadTexture(folder + "/normal.png");
    metallicMap = TextureLoader::loadTexture(folder + "/metallic.png");
    roughnessMap = TextureLoader::loadTexture(folder + "/roughness.png");
    aoMap = TextureLoader::loadTexture(folder + "/ao.png");
}

void PbrTexture::applyToShader(Shader &shader, int startUnit) const {
    shader.use();
    shader.setInt("albedoMap", startUnit + 0);
    shader.setInt("normalMap", startUnit + 1);
    shader.setInt("metallicMap", startUnit + 2);
    shader.setInt("roughnessMap", startUnit + 3);
    shader.setInt("aoMap", startUnit + 4);

    glActiveTexture(GL_TEXTURE0 + startUnit + 0); glBindTexture(GL_TEXTURE_2D, albedoMap);
    glActiveTexture(GL_TEXTURE0 + startUnit + 1); glBindTexture(GL_TEXTURE_2D, normalMap);
    glActiveTexture(GL_TEXTURE0 + startUnit + 2); glBindTexture(GL_TEXTURE_2D, metallicMap);
    glActiveTexture(GL_TEXTURE0 + startUnit + 3); glBindTexture(GL_TEXTURE_2D, roughnessMap);
    glActiveTexture(GL_TEXTURE0 + startUnit + 4); glBindTexture(GL_TEXTURE_2D, aoMap);
}
