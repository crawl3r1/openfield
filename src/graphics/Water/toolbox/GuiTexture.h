#ifndef GUI_TEXTURE_H
#define GUI_TEXTURE_H

#include <glm/glm.hpp>

class GuiTexture {
private:
    unsigned int texture;
    glm::vec2 position;
    glm::vec2 scale;

public:
    GuiTexture(unsigned int texture, glm::vec2 position, glm::vec2 scale)
        : texture(texture), position(position), scale(scale) {
    }

    unsigned int getTexture() const {
        return texture;
    }

    glm::vec2 getPosition() const {
        return position;
    }

    glm::vec2 getScale() const {
        return scale;
    }
    
    void setPosition(glm::vec2 pos) {
        this->position = pos;
    }
    
    void setScale(glm::vec2 scale) {
        this->scale = scale;
    }
};

#endif // GUI_TEXTURE_H