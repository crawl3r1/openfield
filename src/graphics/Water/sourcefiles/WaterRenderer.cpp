#include "../headers/WaterRenderer.h"
#include "../toolbox/Maths.h"
//
// WaterRenderer::WaterRenderer(Loader &loader, WaterShader *shader, const glm::mat4 &projectionMatrix) {
//     this->shader = shader;
//
//     shader->use(); // В Java было start()
//     shader->loadProjectionMatrix(projectionMatrix);
//     glUseProgram(0); // В Java было stop()
//
//     setUpVAO(loader);
// }

WaterRenderer::WaterRenderer(Loader &loader, WaterShader *shader,
                             const glm::mat4 &projectionMatrix, WaterFrameBuffers *fbos): fbos(fbos), shader(shader) {
    dudvTexture = loader.loadTexture(DUDV_MAP);
    shader->use(); // В Java было start()
    shader->connectTextureUnits();
    shader->loadProjectionMatrix(projectionMatrix);
    glUseProgram(0); // В Java было stop()

    setUpVAO(loader);
}


void WaterRenderer::render(const std::vector<WaterTile> &water, Camera &camera, float deltaTime) {
    prepareRender(camera, deltaTime);

    for (const WaterTile &tile: water) {
        // Предполагаем, что в Maths.h есть аналогичный статический метод.
        // Если нет, здесь нужен код на glm::translate/scale.
        glm::mat4 modelMatrix = Maths::createTransformationMatrix(
            glm::vec3(tile.getX(), tile.getHeight(), tile.getZ()),
            0, 0, 0,
            WaterTile::TILE_SIZE
        );

        shader->loadModelMatrix(modelMatrix);
        glDrawArrays(GL_TRIANGLES, 0, quad.getVertexCount());
    }

    unbind();
}

void WaterRenderer::prepareRender(Camera &camera, float deltaTime) {
    shader->use();
    shader->loadViewMatrix(camera);
    moveFactor += WAVE_SPEED * deltaTime;
    moveFactor = std::fmod(moveFactor, 1.0f);
    shader->loadMoveFactor(moveFactor);
    glBindVertexArray(quad.getVaoID());
    glEnableVertexAttribArray(0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fbos->getReflectionTexture());
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, fbos->getRefractionTexture());
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, dudvTexture);
}

void WaterRenderer::unbind() {
    glDisableVertexAttribArray(0);
    glBindVertexArray(0);
    glUseProgram(0); // stop()
}

void WaterRenderer::setUpVAO(Loader &loader) {
    // В Java массив создается просто. В C++ лучше использовать vector для передачи в Loader,
    // чтобы метод знал количество элементов, либо передавать массив и размер.
    // Зависит от реализации вашего Loader::loadToVAO.
    std::vector<float> vertices = {-1, -1, -1, 1, 1, -1, 1, -1, -1, 1, 1, 1};

    // Если ваш Loader принимает std::vector:
    quad = loader.loadToVAO(vertices, 2);

    // Если ваш Loader принимает (float* data, int count, int dimensions):
    // quad = loader.loadToVAO(vertices.data(), vertices.size(), 2);
}
