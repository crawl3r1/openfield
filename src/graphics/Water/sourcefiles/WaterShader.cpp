#include "../headers/WaterShader.h"
#include "../toolbox/Maths.h"
#include "../../../core/Camera.h"

WaterShader::WaterShader()
    : Shader(VERTEX_FILE, FRAGMENT_FILE, ShaderType::Water) {
    // В Java здесь вызывался bindAttributes() и getAllUniformLocations().
    // В вашем C++ классе Shader это не требуется:
    // 1. Атрибуты должны быть заданы через layout(location=0) в самом файле шейдера.
    // 2. Юниформы ищутся по имени автоматически в методах set...() базового класса.
}

void WaterShader::loadProjectionMatrix(const glm::mat4 &projection) {
    setMat4("projectionMatrix", projection);
}

void WaterShader::loadViewMatrix(Camera &camera) {
    // Используем Maths::createViewMatrix (предполагаем, что он статичный, как в Java)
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
