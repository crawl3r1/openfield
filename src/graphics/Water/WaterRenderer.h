#ifndef WATER_RENDERER_H
#define WATER_RENDERER_H

#include <vector>
#include <GL/glew.h>
#include "glm/glm.hpp"

#include "WaterShader.h"
#include "WaterTile.h"
#include "RawModel.h" // Проверьте путь к RawModel.h
#include "Loader.h"   // Проверьте путь к Loader.h
#include "../../core/Camera.h" // Проверьте путь к Camera.h

class WaterRenderer {
private:
    RawModel quad;
    WaterShader *shader; // Используем указатель, так как объект шейдера живет дольше рендера

    void prepareRender(Camera &camera);

    void unbind();

    void setUpVAO(Loader &loader);

public:
    // Принимаем loader по ссылке, shader по указателю (или ссылке), projection по ссылке
    WaterRenderer(Loader &loader, WaterShader *shader, const glm::mat4 &projectionMatrix);

    void render(const std::vector<WaterTile> &water, Camera &camera);
};

#endif // WATER_RENDERER_H
