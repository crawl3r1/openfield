#pragma once

#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <algorithm> // Для std::min/max

#include "../../core/Camera.h"
#include "../tools/Shader.h"

class GrassRenderer {
public:
    // Константы для геометрии травинки
    static constexpr int VERTEX_COUNT = 4;
    static constexpr int INDEX_COUNT = 6;
    static constexpr int INSTANCE_ATTRIB_SIZE = 6; // 4 (PosXYZW) + 2 (WindUV)

    // Конструктор: принимает Шейдер и данные Высот
    GrassRenderer(Shader& shader, const std::vector<float>& heights, int mapWidth, int mapHeight);

    ~GrassRenderer();

    // Загрузка текстур
    void loadAssets(const std::string& grassMaskPath, const std::string& windNoisePath);

    // Основной метод отрисовки
    void render(Camera& camera, const glm::mat4& projection, float time);

    // Настройки внешнего вида (для передачи в шейдер)
    void setWindParams(float strength, float speed, float scale);
    void setColors(glm::vec3 albedo1, glm::vec3 albedo2, glm::vec4 tip, glm::vec4 ao);
    void setFogParams(glm::vec4 color, float density, float offset);
    void setLightDir(const glm::vec3& dir);

private:
    void initRenderData();
    void generateGrassPositions(const std::vector<float>& heights, int width, int height);
    unsigned int loadTexture(const std::string& path);

    // Ссылки на внешние объекты
    Shader& grassShader;

    // OpenGL ID
    unsigned int VAO = 0, VBO = 0, EBO = 0;
    unsigned int instanceVBO = 0;

    // Текстуры
    unsigned int grassMaskTexID = 0;
    unsigned int windNoiseTexID = 0;

    // Данные
    // Каждый элемент: (Pos.x, Pos.y, Pos.z, RotW) и (WindUV.x, WindUV.y)
    std::vector<float> instanceData;
    int instanceCount = 0;

    // Параметры для шейдера
    glm::vec4 _Albedo1 = glm::vec4(0.1f, 0.4f, 0.05f, 1.0f);
    glm::vec4 _Albedo2 = glm::vec4(0.4f, 0.8f, 0.2f, 1.0f);
    glm::vec4 _TipColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    glm::vec4 _AOColor = glm::vec4(0.2f, 0.2f, 0.2f, 1.0f);

    float _Scale = 1.0f;
    float _Droop = 0.5f;
    float windStrength = 1.0f;
    float windSpeed = 1.0f;
    float windScale = 0.05f;

    glm::vec4 _FogColor = glm::vec4(0.7f, 0.8f, 0.9f, 1.0f);
    float _FogDensity = 0.005f;
    float _FogOffset = 100.0f;
    glm::vec3 _WorldSpaceLightDir = glm::vec3(0.0f, -1.0f, 0.0f);
};
