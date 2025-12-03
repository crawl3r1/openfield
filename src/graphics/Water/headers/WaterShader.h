#ifndef WATER_SHADER_H
#define WATER_SHADER_H
#pragma once

// Подключаем ваш базовый класс.
// Если Shader.h лежит в корне, путь может быть "../Shader.h" или просто "Shader.h",
// зависит от настроек include directories в IDE.
#include "Light.h"
#include "../../tools/Shader.h"
#include "glm/glm.hpp"

// Forward declaration, чтобы не тянуть лишние хедеры сюда.
// Предполагаем, что класс Camera существует (обычно в entities/Camera.h)
class Camera;

    class WaterShader : public ::Shader { // Наследуемся от глобального Shader
    private:
        // Пути к шейдерам. Убедитесь, что файлы лежат именно там относительно .exe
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