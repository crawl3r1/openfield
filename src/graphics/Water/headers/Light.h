#pragma once

// Включаем GLM для математических операций
// GLEW здесь не нужен, так как Light — это только модель данных.
#include <glm/glm.hpp> 

/**
 * @brief Представляет источник света в 3D-мире.
 */
class Light {
private:
    // Положение источника света в мировых координатах
    glm::vec3 position; 
    // Цвет света (R, G, B)
    glm::vec3 colour;

    // Вектор аттенюации (Константа, Линейная, Квадратичная)
    // По умолчанию (1, 0, 0) для направленного света
    glm::vec3 attenuation; 

public:
    // --- Конструкторы ---

    /**
     * @brief Конструктор для направленного света (без аттенюации).
     * @param position Позиция света.
     * @param colour Цвет света.
     */
    Light(const glm::vec3& position, const glm::vec3& colour) :
        position(position), 
        colour(colour), 
        attenuation(1.0f, 0.0f, 0.0f) {}

    /**
     * @brief Конструктор для точечного света (с аттенюацией).
     * @param position Позиция света.
     * @param colour Цвет света.
     * @param attenuation Вектор аттенюации.
     */
    Light(const glm::vec3& position, const glm::vec3& colour, const glm::vec3& attenuation) :
        position(position), 
        colour(colour), 
        attenuation(attenuation) {}

    // --- Геттеры ---
    
    // Возвращаем ссылку на константу, чтобы избежать ненужного копирования
    const glm::vec3& getPosition() const {
        return position;
    }

    const glm::vec3& getColour() const {
        return colour;
    }
    
    const glm::vec3& getAttenuation() const {
        return attenuation;
    }

    // --- Сеттеры ---

    void setPosition(const glm::vec3& position) {
        this->position = position;
    }

    void setColour(const glm::vec3& colour) {
        this->colour = colour;
    }
    
    void setAttenuation(const glm::vec3& attenuation) {
        this->attenuation = attenuation;
    }
};