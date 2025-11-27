// #pragma once
// #ifndef WATER_H
// #define WATER_H
//
// #include "../core/Camera.h"
// #include "PBR/IBLPrecompute.h"
// #include "Heightmap.h"
// #include "Shader.h"
//
// class Water {
// public:
//     Water(float worldSize = 10000.0f, float height = 12.0f);
//     ~Water();
//
//     void render(Camera &camera, const IBLPrecompute &ibl, float deltaTime, const HeightMap& terrain);
//
// private:
//     unsigned int VAO = 0, VBO = 0;
//     Shader shader;
//     float waterSize;
//     float waterHeight;
//
//     // textures
//     unsigned int dudvMap = 0; // distortion
//     unsigned int normalMap = 0; // animated water normals
//
//     float moveFactor = 0.0f;
//     float tiling = 60.0f;
// };
//
// #endif //WATER_H
