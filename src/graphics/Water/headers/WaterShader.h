#ifndef WATER_SHADER_H
#define WATER_SHADER_H
#pragma once

#include "Light.h"
#include "../../tools/Shader.h"
#include "glm/glm.hpp"

class Camera;

    class WaterShader : public ::Shader { // Наследуемся от глобального Shader
    private:
        static constexpr const char* VERTEX_FILE = "res/shaders/water/water.vert";
        static constexpr const char* FRAGMENT_FILE = "res/shaders/water/water.frag";
    public:
        WaterShader();

        void loadProjectionMatrix(const glm::mat4& projection);
        void loadViewMatrix(Camera& camera);
        void loadModelMatrix(const glm::mat4& modelMatrix);
        void connectTextureUnits();
        void loadLight(Light* sun);
        void loadMoveFactor(float factor);

    };


#endif // WATER_SHADER_H