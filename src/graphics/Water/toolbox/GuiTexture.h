#ifndef GUI_TEXTURE_H
#define GUI_TEXTURE_H

#include <glm/glm.hpp>

class GuiTexture {
private:
    unsigned int texture; // ID текстуры OpenGL
    glm::vec2 position;   // Позиция (x, y) от -1.0 до 1.0 (центр экрана 0,0)
    glm::vec2 scale;      // Масштаб (x, y) от 0.0 до 1.0

public:
    // Конструктор
    GuiTexture(unsigned int texture, glm::vec2 position, glm::vec2 scale)
        : texture(texture), position(position), scale(scale) {
    }

    // Геттеры (реализованы в .h для инлайнинга)
    unsigned int getTexture() const {
        return texture;
    }

    glm::vec2 getPosition() const {
        return position;
    }

    glm::vec2 getScale() const {
        return scale;
    }
    
    // Сеттеры (полезны для анимации GUI, например, кнопок)
    void setPosition(glm::vec2 pos) {
        this->position = pos;
    }
    
    void setScale(glm::vec2 scale) {
        this->scale = scale;
    }
};

#endif // GUI_TEXTURE_H