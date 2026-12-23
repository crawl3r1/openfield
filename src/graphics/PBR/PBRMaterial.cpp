#include "PBRMaterial.h"

#include <filesystem>

PBRMaterial PBRMaterial::fromFolder(const std::string &folderPath) {
    PBRMaterial mat;

    auto load = [&](const std::string &name, unsigned int &id) {
        std::string path = folderPath + "/" + name;
        if (std::filesystem::exists(path)) {
            id = TextureLoader::loadTexture(path);
            std::cout << "Loaded PBR: " << name << " -> " << path << '\n';
        } else {
            std::cerr << "Failed to load PBR: " << name << '\n';
            id = 0;
        }
    };

    load("albedo.png", mat.albedo);
    load("normal.png", mat.normal);
    load("metallic.png", mat.metallic);
    load("roughness.png", mat.roughness);
    load("ao.png", mat.ao);

    if (!mat.metallic)   load("arm.png", mat.metallic);
    if (!mat.roughness)  load("arm.png", mat.roughness);
    if (!mat.ao)         load("arm.png", mat.ao);

    if (!mat.albedo) load("basecolor.png", mat.albedo);
    if (!mat.normal) load("normal_opengl.png", mat.normal);\
    if (!mat.metallic) load("metallicroughness.png", mat.metallic);
    if (!mat.roughness) load("roughness.png", mat.roughness);
    if (!mat.ao) load("ambient_occlusion.png", mat.ao);

    return mat;
}

void PBRMaterial::bind(Shader &shader, int startSlot) const {
    auto bindTex = [&](const std::string &name, unsigned int id, int slot) {
        if (id != 0) {
            glActiveTexture(GL_TEXTURE0 + slot);
            glBindTexture(GL_TEXTURE_2D, id);
            shader.setInt(name, slot);
        }
    };

    bindTex("material.albedo", albedo, startSlot + 0);
    bindTex("material.normal", normal, startSlot + 1);
    bindTex("material.metallic", metallic, startSlot + 2);
    bindTex("material.roughness", roughness, startSlot + 3);
    bindTex("material.ao", ao, startSlot + 4);

}

void PBRMaterial::cleanup() {
    if (albedo) glDeleteTextures(1, &albedo);
    if (normal) glDeleteTextures(1, &normal);
    if (metallic) glDeleteTextures(1, &metallic);
    if (roughness) glDeleteTextures(1, &roughness);
    if (ao) glDeleteTextures(1, &ao);
}
