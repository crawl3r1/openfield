#include "TreeInstancing.h"
#include <random>
#include <iostream>

TreeInstancing::TreeInstancing(Model* treeModel, HeightMap* terrain)
    : model(treeModel), terrain(terrain), instanceVBO(0) {
}

TreeInstancing::~TreeInstancing() {
    if (instanceVBO) {
        glDeleteBuffers(1, &instanceVBO);
    }
}

bool TreeInstancing::isValidTreePosition(const glm::vec3& pos) {
    // Получаем высоту в этой позиции
    float height = terrain->getHeightWorld(pos.x, pos.z);

    // Деревья только на определенных высотах
    if (height < 5.0f || height > 150.0f) {
        return false; // Не в озере и не на высоких горах
    }

    // Проверяем наклон (используем соседние точки)
    float h1 = terrain->getHeightWorld(pos.x + 1.0f, pos.z);
    float h2 = terrain->getHeightWorld(pos.x - 1.0f, pos.z);
    float h3 = terrain->getHeightWorld(pos.x, pos.z + 1.0f);
    float h4 = terrain->getHeightWorld(pos.x, pos.z - 1.0f);

    float slopeX = std::abs(h1 - h2) / 2.0f;
    float slopeZ = std::abs(h3 - h4) / 2.0f;
    float totalSlope = std::sqrt(slopeX * slopeX + slopeZ * slopeZ);

    // Деревья только на пологих склонах
    if (totalSlope > 0.5f) {
        return false;
    }

    return true;
}

void TreeInstancing::generateTrees(int count, int seed) {
    trees.clear();
    modelMatrices.clear();

    std::mt19937 rng(seed);

    glm::vec2 terrainSize = terrain->getTerrainScale();
    float halfWidth = terrainSize.x / 2.0f;
    float halfHeight = terrainSize.y / 2.0f;

    std::uniform_real_distribution<float> distX(-halfWidth + 50.0f, halfWidth - 50.0f);
    std::uniform_real_distribution<float> distZ(-halfHeight + 50.0f, halfHeight - 50.0f);
    std::uniform_real_distribution<float> distRotation(0.0f, 360.0f);
    std::uniform_real_distribution<float> distScale(0.8f, 1.3f);
    std::uniform_real_distribution<float> distChance(0.0f, 1.0f);

    std::cout << "Generating trees..." << std::endl;

    int attempts = 0;
    int maxAttempts = count * 10; // Пробуем в 10 раз больше для лучшего распределения
    int placed = 0;

    // Используем простую сетку для избежания слишком плотного размещения
    const float minDistance = 8.0f; // Минимальное расстояние между деревьями

    while (placed < count && attempts < maxAttempts) {
        attempts++;

        float x = distX(rng);
        float z = distZ(rng);

        glm::vec3 position(x, 0.0f, z);

        // Проверяем валидность позиции
        if (!isValidTreePosition(position)) {
            continue;
        }

        // Проверяем минимальное расстояние до других деревьев
        bool tooClose = false;
        for (const auto& tree : trees) {
            float dx = tree.position.x - x;
            float dz = tree.position.z - z;
            float dist = std::sqrt(dx * dx + dz * dz);

            if (dist < minDistance) {
                tooClose = true;
                break;
            }
        }

        if (tooClose) {
            continue;
        }

        // Добавляем случайность - не все подходящие места заполняем
        if (distChance(rng) > 0.7f) { // 70% шанс разместить дерево
            continue;
        }

        // Получаем точную высоту террейна
        float y = terrain->getHeightWorld(x, z);
        position.y = y;

        TreeInstance tree;
        tree.position = position;
        tree.rotation = distRotation(rng);
        tree.scale = distScale(rng);

        trees.push_back(tree);
        placed++;

        if (placed % 100 == 0) {
            std::cout << "  Placed: " << placed << " / " << count << std::endl;
        }
    }

    std::cout << "Generated " << trees.size() << " trees (attempted: " << attempts << ")" << std::endl;

    // Создаем матрицы трансформаций
    updateInstanceBuffer();
}

void TreeInstancing::updateInstanceBuffer() {
    modelMatrices.clear();
    modelMatrices.reserve(trees.size());

    for (const auto& tree : trees) {
        glm::mat4 model = glm::mat4(1.0f);

        // Позиция
        model = glm::translate(model, tree.position);

        // Поворот
        model = glm::rotate(model, glm::radians(tree.rotation), glm::vec3(0.0f, 1.0f, 0.0f));

        // Масштаб
        model = glm::scale(model, glm::vec3(tree.scale));

        modelMatrices.push_back(model);
    }

    // Создаем VBO для инстансинга
    if (instanceVBO) {
        glDeleteBuffers(1, &instanceVBO);
    }

    glGenBuffers(1, &instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, modelMatrices.size() * sizeof(glm::mat4),
                 modelMatrices.data(), GL_STATIC_DRAW);

    // Настраиваем атрибуты для всех мешей модели
    for (unsigned int i = 0; i < model->meshes.size(); i++) {
        unsigned int VAO = model->meshes[i].VAO;
        glBindVertexArray(VAO);

        // Матрица модели занимает 4 атрибута (по vec4 на столбец)
        std::size_t vec4Size = sizeof(glm::vec4);
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)0);
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(1 * vec4Size));
        glEnableVertexAttribArray(5);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(2 * vec4Size));
        glEnableVertexAttribArray(6);
        glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, 4 * vec4Size, (void*)(3 * vec4Size));

        glVertexAttribDivisor(3, 1);
        glVertexAttribDivisor(4, 1);
        glVertexAttribDivisor(5, 1);
        glVertexAttribDivisor(6, 1);

        glBindVertexArray(0);
    }
}

void TreeInstancing::render(const glm::mat4& projection, const glm::mat4& view, Shader& shader) {
    if (trees.empty()) return;

    shader.use();
    shader.setMat4("projection", projection);
    shader.setMat4("view", view);

    // Рендерим все деревья за один draw call (instanced rendering)
    for (unsigned int i = 0; i < model->meshes.size(); i++) {
        glBindVertexArray(model->meshes[i].VAO);

        // Биндим текстуры меша
        unsigned int diffuseNr = 1;
        unsigned int specularNr = 1;
        unsigned int normalNr = 1;

        for (unsigned int j = 0; j < model->meshes[i].textures.size(); j++) {
            glActiveTexture(GL_TEXTURE0 + j);

            std::string number;
            std::string name = model->meshes[i].textures[j].type;
            if (name == "texture_diffuse")
                number = std::to_string(diffuseNr++);
            else if (name == "texture_specular")
                number = std::to_string(specularNr++);
            else if (name == "texture_normal")
                number = std::to_string(normalNr++);

            shader.setInt(("material." + name + number).c_str(), j);
            glBindTexture(GL_TEXTURE_2D, model->meshes[i].textures[j].id);
        }

        // Instanced draw call
        glDrawElementsInstanced(GL_TRIANGLES,
                                model->meshes[i].indices.size(),
                                GL_UNSIGNED_INT,
                                0,
                                trees.size());

        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE0);
    }
}