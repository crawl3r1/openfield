#pragma once

#include <glm/glm.hpp>

class Light {
private:
    glm::vec3 position;
    glm::vec3 colour;

    glm::vec3 attenuation;

public:
    Light(const glm::vec3& position, const glm::vec3& colour) :
        position(position), 
        colour(colour), 
        attenuation(1.0f, 0.0f, 0.0f) {}

    Light(const glm::vec3& position, const glm::vec3& colour, const glm::vec3& attenuation) :
        position(position), 
        colour(colour), 
        attenuation(attenuation) {}

    const glm::vec3& getPosition() const {
        return position;
    }

    const glm::vec3& getColour() const {
        return colour;
    }
    
    const glm::vec3& getAttenuation() const {
        return attenuation;
    }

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