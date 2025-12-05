#include "GrassRenderer.h"
#include <iostream>
#include <random>

// Константы и stbi_image включения опущены для краткости,
// но должны быть включены для компиляции.

// --- Конструктор ---
GrassRenderer::GrassRenderer(Shader& shader, const std::vector<float>& heights, int mapWidth, int mapHeight)
    : grassShader(shader) // ✅ Используем ссылку на ваш Shader класс
{
    // Устанавливаем _Scale и _Droop как константы, пока не будет set-метода
    _Scale = 1.5f;
    _Droop = 0.5f;

    generateGrassPositions(heights, mapWidth, mapHeight);
    initRenderData();
}

// --- Деструктор ---
GrassRenderer::~GrassRenderer() {
    if (VAO) glDeleteVertexArrays(1, &VAO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (EBO) glDeleteBuffers(1, &EBO);
    if (instanceVBO) glDeleteBuffers(1, &instanceVBO);
    if (grassMaskTexID) glDeleteTextures(1, &grassMaskTexID);
    if (windNoiseTexID) glDeleteTextures(1, &windNoiseTexID);
}

// --- Генерация позиций (сохранена логика Instanced-буфера) ---
void GrassRenderer::generateGrassPositions(const std::vector<float>& heights, int width, int height) {
    instanceData.clear();

    // НАСТРОЙКИ ГЕНЕРАЦИИ
    const float DENSITY = 0.6f;
    const float POSITION_JITTER = 0.4f;
    const float WIND_UV_SCALE = 0.01f; // Масштаб для WindUV

    // RNG Setup
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    std::uniform_real_distribution<float> distOffset(-POSITION_JITTER, POSITION_JITTER);
    std::uniform_real_distribution<float> distAngle(0.0f, 6.2831853f); // 0..2PI

    for (int z = 0; z < height; ++z) {
        for (int x = 0; x < width; ++x) {
            if (dist01(rng) > DENSITY) continue;

            if (z * width + x >= heights.size()) continue;
            float h = heights[z * width + x];
            if (h < 1.0f) continue;

            // Координаты (центрированные, как в HeightMap)
            float worldX = (float)x - (float)width / 2.0f;
            float worldZ = (float)z - (float)height / 2.0f;

            // Добавляем шум к позиции
            worldX += distOffset(rng);
            worldZ += distOffset(rng);

            // Случайный угол поворота хранится в W компоненте
            float angle = distAngle(rng);

            // Wind UV для сэмплирования шума ветра
            float windUV_x = worldX * WIND_UV_SCALE;
            float windUV_y = worldZ * WIND_UV_SCALE;

            // Сохраняем 6 float: Pos(x,y,z), Rot(w), WindUV(x,y)
            instanceData.push_back(worldX);
            instanceData.push_back(h - 0.1f); // y - 0.1 для утопления
            instanceData.push_back(worldZ);
            instanceData.push_back(angle);
            instanceData.push_back(windUV_x); // Wind UV X
            instanceData.push_back(windUV_y); // Wind UV Y
        }
    }

    instanceCount = static_cast<int>(instanceData.size() / INSTANCE_ATTRIB_SIZE);
    std::cout << "Grass initialized: " << instanceCount << " blades created." << std::endl;
}

// --- Настройка OpenGL буферов ---
void GrassRenderer::initRenderData() {
    float vertices[] = {
        // Pos (x,y,z)      // UV (u,v)
        -0.5f, 0.0f, 0.0f,  0.0f, 0.0f, // 0. Низ-Лево
         0.5f, 0.0f, 0.0f,  1.0f, 0.0f, // 1. Низ-Право
         0.5f, 2.0f, 0.0f,  1.0f, 1.0f, // 2. Верх-Право
        -0.5f, 2.0f, 0.0f,  0.0f, 1.0f  // 3. Верх-Лево
    };

    unsigned int indices[] = { 0, 1, 2, 2, 3, 0 };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glGenBuffers(1, &instanceVBO);

    glBindVertexArray(VAO);

    // 1. VBO (Вершины меша)
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Атрибуты вершин (0 = Pos, 1 = UV)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    // 2. EBO (Индексы)
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // 3. Instance VBO (Позиции травинок)
    // 6 float на инстанс: (Pos.x,y,z), Rot(w), WindUV(x,y)
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, instanceData.size() * sizeof(float), instanceData.data(), GL_STATIC_DRAW);

    // CRITICAL: INSTANCING ATTRIBUTES
    // Size of one element in the VBO (6 floats)
    GLsizei stride = INSTANCE_ATTRIB_SIZE * sizeof(float);

    // Attribute 2: aInstancePosXYZW (Pos.x,y,z, Rot.w)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glVertexAttribDivisor(2, 1); // ✅ Per-instance

    // Attribute 3: aInstanceUV (WindUV.x,y)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(float)));
    glVertexAttribDivisor(3, 1); // ✅ Per-instance

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}


// --- Главный метод отрисовки ---
void GrassRenderer::render(Camera& camera, const glm::mat4& projection, float time) {
    if (instanceCount == 0 || !VAO) return;

    // Получаем матрицу View от камеры
    glm::mat4 view = camera.GetViewMatrix();

    grassShader.use();

    // --- Матрицы и Позиция Камеры ---
    grassShader.setMat4("projection", projection);
    grassShader.setMat4("view", view);
    // Для тумана и расстояния
    grassShader.setVec3("_WorldSpaceCameraPos", camera.Position);

    // --- Общие Параметры ---
    grassShader.setFloat("time", time);
    grassShader.setFloat("_Scale", _Scale);
    grassShader.setFloat("_Droop", _Droop);

    // --- Параметры Ветра ---
    grassShader.setFloat("windStrength", windStrength);
    grassShader.setFloat("windSpeed", windSpeed);
    grassShader.setFloat("windScale", windScale);

    // --- Цвета ---
    grassShader.setVec4("_Albedo1", _Albedo1);
    grassShader.setVec4("_Albedo2", _Albedo2);
    grassShader.setVec4("_TipColor", _TipColor);
    grassShader.setVec4("_AOColor", _AOColor);

    // --- Туман ---
    grassShader.setVec4("_FogColor", _FogColor);
    grassShader.setFloat("_FogDensity", _FogDensity);
    grassShader.setFloat("_FogOffset", _FogOffset);

    // --- Свет ---
    grassShader.setVec3("_WorldSpaceLightDir", _WorldSpaceLightDir);

    // --- Текстуры ---
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, grassMaskTexID);
    grassShader.setInt("grassMask", 0); // HLSL шейдер не использовал этот uniform.
                                        // Если вы хотите Alpha Testing, вам нужно его добавить во Fragment Shader.

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, windNoiseTexID);
    grassShader.setInt("_WindTex", 1); // ✅ Используем имя из HLSL

    // Отрисовка
    glDisable(GL_CULL_FACE); // Трава должна быть двусторонней

    glBindVertexArray(VAO);
    glDrawElementsInstanced(GL_TRIANGLES, INDEX_COUNT, GL_UNSIGNED_INT, 0, instanceCount);
    glBindVertexArray(0);

    glEnable(GL_CULL_FACE);
}

// --- Setters (для удобной настройки) ---

void GrassRenderer::setWindParams(float strength, float speed, float scale) {
    windStrength = strength;
    windSpeed = speed;
    windScale = scale;
}

void GrassRenderer::setColors(glm::vec3 albedo1, glm::vec3 albedo2, glm::vec4 tip, glm::vec4 ao) {
    _Albedo1 = glm::vec4(albedo1, 1.0f);
    _Albedo2 = glm::vec4(albedo2, 1.0f);
    _TipColor = tip;
    _AOColor = ao;
}

void GrassRenderer::setFogParams(glm::vec4 color, float density, float offset) {
    _FogColor = color;
    _FogDensity = density;
    _FogOffset = offset;
}

void GrassRenderer::setLightDir(const glm::vec3& dir) {
    _WorldSpaceLightDir = dir;
}

// ... (loadTexture implementation assumed, it requires stb_image) ...