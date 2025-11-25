#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../../core/Camera.h"  // Assuming Camera is defined here


class Maths {
public:
    static glm::mat4 createTransformationMatrix(const glm::vec3 &translation, float rx, float ry, float rz,
                                                float scale) {
        glm::mat4 matrix(1.0f);
        matrix = glm::translate(matrix, translation);
        matrix = glm::rotate(matrix, glm::radians(rx), glm::vec3(1.0f, 0.0f, 0.0f));
        matrix = glm::rotate(matrix, glm::radians(ry), glm::vec3(0.0f, 1.0f, 0.0f));
        matrix = glm::rotate(matrix, glm::radians(rz), glm::vec3(0.0f, 0.0f, 1.0f));
        matrix = glm::scale(matrix, glm::vec3(scale, scale, scale));
        return matrix;
    }

    static glm::mat4 createViewMatrix(const Camera &camera) {
        glm::mat4 viewMatrix(1.0f);
        viewMatrix = glm::rotate(viewMatrix, glm::radians(camera.getPitch()), glm::vec3(1.0f, 0.0f, 0.0f));
        viewMatrix = glm::rotate(viewMatrix, glm::radians(camera.getYaw()), glm::vec3(0.0f, 1.0f, 0.0f));
        glm::vec3 cameraPos = camera.getPosition();
        glm::vec3 negativeCameraPos = glm::vec3(-cameraPos.x, -cameraPos.y, -cameraPos.z);
        viewMatrix = glm::translate(viewMatrix, negativeCameraPos);
        return viewMatrix;
    }
};
