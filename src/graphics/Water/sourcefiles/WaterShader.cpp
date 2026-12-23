#include "../headers/WaterShader.h"
#include "../toolbox/Maths.h"
#include "../../../core/Camera.h"

WaterShader::WaterShader()
    : Shader(VERTEX_FILE, FRAGMENT_FILE, ShaderType::Water) {
}

void WaterShader::loadProjectionMatrix(const glm::mat4 &projection) {
    setMat4("projectionMatrix", projection);
}

void WaterShader::loadViewMatrix(Camera &camera) {
    glm::mat4 viewMatrix = camera.GetViewMatrix();
    setMat4("viewMatrix", viewMatrix);
    setVec3("cameraPosition", camera.getPosition());
}

void WaterShader::loadModelMatrix(const glm::mat4 &modelMatrix) {
    setMat4("modelMatrix", modelMatrix);
}

void WaterShader::connectTextureUnits() {
    setInt("reflectionTexture", 0);
    setInt("refractionTexture", 1);
    setInt("dudvMap", 2);
    setInt("normalMap", 3);
    setInt("depthMap", 4);
}

void WaterShader::loadLight(Light* sun) {
    setVec3("lightColour", sun->getColour());
    setVec3("lightPosition", sun->getPosition());
}

void WaterShader::loadMoveFactor(float factor) {
    setFloat("moveFactor", factor);
}
