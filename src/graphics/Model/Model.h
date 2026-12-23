#ifndef OPENFIELD_MODEL_H
#define OPENFIELD_MODEL_H

#include <GL/glew.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <stb_image.h>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "Mesh.h"
#include "../PBR/PBRMaterial.h"
#include "../tools/Shader.h"

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>
#include <print>

using namespace std;

inline unsigned int TextureFromFile(const char *path, const string &directory, bool gamma, const aiScene *scene);

class Model {
private:
    const aiScene* m_scene = nullptr;
public:
    vector<Texture> textures_loaded;
    vector<Mesh> meshes;
    vector<PBRMaterial> materials;
    string directory;
    bool gammaCorrection;
    bool usePBR = false;

    Model() : gammaCorrection(false) {
    }

    Model(string const &path, bool gamma = false) : gammaCorrection(gamma) {
        loadModel(path);
    }

    glm::vec3 GetCenter() {
        glm::vec3 min(FLT_MAX);
        glm::vec3 max(-FLT_MAX);

        for (const auto &mesh: meshes) {
            for (const auto &v: mesh.vertices) {
                min.x = std::min(min.x, v.Position.x);
                min.y = std::min(min.y, v.Position.y);
                min.z = std::min(min.z, v.Position.z);

                max.x = std::max(max.x, v.Position.x);
                max.y = std::max(max.y, v.Position.y);
                max.z = std::max(max.z, v.Position.z);
            }
        }
        return (min + max);
    }


    void Draw(Shader &shader) {
        for (unsigned int i = 0; i < meshes.size(); i++) {
            if (usePBR && i < materials.size()) {
                materials[i].bind(shader, 0);
            }
            meshes[i].Draw(shader);
        }
    }

    void loadPBRMaterialsFromFolder(const string &folderPath) {
        usePBR = true;
        materials.clear();
        materials.push_back(PBRMaterial::fromFolder(folderPath));

        cout << "Loaded PBR Materials from: " << folderPath << endl;
    }

private:
    void loadModel(string const &path) {
        Assimp::Importer importer;
        m_scene = importer.ReadFile(path,
            aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_FlipUVs |
            aiProcess_CalcTangentSpace);

        if (!m_scene || m_scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !m_scene->mRootNode) {
            cout << "ERROR::ASSIMP:: " << importer.GetErrorString() << '\n';
            return;
        }
        directory = path.substr(0, path.find_last_of('/'));

        processNode(m_scene->mRootNode, m_scene);
        tryLoadPBRMaterials(m_scene);
    }

    void tryLoadPBRMaterials(const aiScene *scene) {
        if (scene->mNumMaterials == 0) return;

        for (unsigned int i = 0; i < scene->mNumMaterials; i++) {
            aiMaterial *material = scene->mMaterials[i];
            PBRMaterial pbrMat;

            aiString texPath;

            // Base Color (albedo)
            if (material->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS ||
                material->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS) {
                pbrMat.albedo = TextureFromFile(texPath.C_Str(), directory, false, scene); // <-- Передаем scene
                }

            // Normal map
            if (material->GetTexture(aiTextureType_NORMALS, 0, &texPath) == AI_SUCCESS) {
                pbrMat.normal = TextureFromFile(texPath.C_Str(), directory, false, scene);
            }

            // Metallic
            if (material->GetTexture(aiTextureType_METALNESS, 0, &texPath) == AI_SUCCESS) {
                pbrMat.metallic = TextureFromFile(texPath.C_Str(), directory, false, scene);
            }

            // Roughness
            if (material->GetTexture(aiTextureType_DIFFUSE_ROUGHNESS, 0, &texPath) == AI_SUCCESS) {
                pbrMat.roughness = TextureFromFile(texPath.C_Str(), directory, false, scene);
            }

            // AO
            if (material->GetTexture(aiTextureType_AMBIENT_OCCLUSION, 0, &texPath) == AI_SUCCESS ||
                material->GetTexture(aiTextureType_LIGHTMAP, 0, &texPath) == AI_SUCCESS) {
                pbrMat.ao = TextureFromFile(texPath.C_Str(), directory, false, scene);
                }

            if (pbrMat.albedo || pbrMat.normal || pbrMat.metallic || pbrMat.roughness) {
                materials.push_back(pbrMat);
                usePBR = true;
            }
        }
    }

    void processNode(aiNode *node, const aiScene *scene) {
        for (unsigned int i = 0; i < node->mNumMeshes; i++) {
            aiMesh *mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++) {
            processNode(node->mChildren[i], scene);
        }
    }

    Mesh processMesh(aiMesh *mesh, const aiScene *scene) {
        vector<Vertex> vertices;
        vector<unsigned int> indices;
        vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
            Vertex vertex;
            glm::vec3 vector;

            vector.x = mesh->mVertices[i].x;
            vector.y = mesh->mVertices[i].y;
            vector.z = mesh->mVertices[i].z;
            vertex.Position = vector;

            if (mesh->HasNormals()) {
                vector.x = mesh->mNormals[i].x;
                vector.y = mesh->mNormals[i].y;
                vector.z = mesh->mNormals[i].z;
                vertex.Normal = vector;
            }

            if (mesh->mTextureCoords[0]) {
                glm::vec2 vec;
                vec.x = mesh->mTextureCoords[0][i].x;
                vec.y = mesh->mTextureCoords[0][i].y;
                vertex.TexCoords = vec;

                vector.x = mesh->mTangents[i].x;
                vector.y = mesh->mTangents[i].y;
                vector.z = mesh->mTangents[i].z;
                vertex.Tangent = vector;

                vector.x = mesh->mBitangents[i].x;
                vector.y = mesh->mBitangents[i].y;
                vector.z = mesh->mBitangents[i].z;
                vertex.Bitangent = vector;
            } else
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);

            vertices.push_back(vertex);
        }

        for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        if (!usePBR) {
            aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
            vector<Texture> diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
            vector<Texture> specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_material");
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
            vector<Texture> normalMaps = loadMaterialTextures(material, aiTextureType_NORMALS, "texture_normal");
            textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
            vector<Texture> heightMaps = loadMaterialTextures(material, aiTextureType_HEIGHT, "texture_height");
            textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());
            vector<Texture> roughnessMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE_ROUGHNESS,
                                                                 "texture_roughness");
            textures.insert(textures.end(), roughnessMaps.begin(), roughnessMaps.end());
            vector<Texture> aoMaps = loadMaterialTextures(material, aiTextureType_AMBIENT_OCCLUSION, "texture_ao");
            textures.insert(textures.end(), aoMaps.begin(), aoMaps.end());
            vector<Texture> metallicMaps = loadMaterialTextures(material, aiTextureType_METALNESS, "texture_metallic");
            textures.insert(textures.end(), metallicMaps.begin(), metallicMaps.end());
            vector<Texture> emissiveMaps = loadMaterialTextures(material, aiTextureType_EMISSIVE, "texture_emissive");
            textures.insert(textures.end(), emissiveMaps.begin(), emissiveMaps.end());
        }

        return Mesh(vertices, indices, textures);
    }

    vector<Texture> loadMaterialTextures(aiMaterial *mat, aiTextureType type, string typeName) {
        vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++) {
            aiString str;
            mat->GetTexture(type, i, &str);
            bool skip = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++) {
                if (std::strcmp(textures_loaded[j].path.data(), str.C_Str()) == 0) {
                    textures.push_back(textures_loaded[j]);
                    skip = true;
                    break;
                }
            }
            if (!skip) {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), this->directory, false, m_scene); // <-- scene
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture);
            }
        }
        return textures;
    }
};

inline unsigned int TextureFromFile(const char *path, const string &directory, bool gamma, const aiScene *scene) {
    string filename = string(path);
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = nullptr;

    // 1. Загрузка данных
    if (filename[0] == '*' && scene != nullptr) {
        // Встроенная текстура (embedded in .glb)
        int texIndex = std::atoi(filename.substr(1).c_str());
        if (texIndex >= 0 && texIndex < scene->mNumTextures) {
            aiTexture* texture = scene->mTextures[texIndex];

            if (texture->mHeight == 0) {
                // Это сжатый буфер (PNG или JPG внутри GLB)
                // stbi_load_from_memory сам определит, есть ли там альфа, но мы просим 4 канала для удобства OpenGL
                data = stbi_load_from_memory(
                    reinterpret_cast<unsigned char*>(texture->pcData),
                    texture->mWidth,
                    &width, &height, &nrComponents,
                    4 // Просим всегда возвращать 4 канала (RGBA)
                );
            } else {
                // Это сырые данные (raw ARGB8888), такое бывает редко в GLB, но Assimp может это выдать
                data = reinterpret_cast<unsigned char*>(texture->pcData);
                width = texture->mWidth;
                height = texture->mHeight;
                nrComponents = 4; // Обычно сырые данные уже идут с альфой
            }
        }
    } else {
        // Обычный файл на диске
        filename = directory + '/' + filename;
        data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 4);
    }

    if (data) {
        GLenum format = GL_RGBA;
        GLenum internalFormat = gamma ? GL_SRGB_ALPHA : GL_RGBA;

        // Если stbi вернул нам 4 канала, но исходник был RGB (nrComponents=3),
        // stbi заполнит альфу единицами (255). Это нормально.
        // Если исходник был PNG с прозрачностью, stbi заполнит альфу корректно.

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        // ВАЖНО ДЛЯ ТРАВЫ/ЛИСТЬЕВ:
        // GL_CLAMP_TO_EDGE предотвращает появление странных рамок или линий по краям прозрачной текстуры
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Освобождаем память (кроме случая raw данных Assimp)
        bool isRawData = (filename[0] == '*' && scene && scene->mTextures[std::atoi(filename.substr(1).c_str())]->mHeight != 0);
        if (!isRawData) {
            stbi_image_free(data);
        }
    } else {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }
    if (width < 2048) std::cout << "Texture: " << filename << " | Channels in file: " << nrComponents << std::endl;

    return textureID;
}

#endif //OPENFIELD_MODEL_H
