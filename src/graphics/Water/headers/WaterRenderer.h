#ifndef WATER_RENDERER_H
#define WATER_RENDERER_H

#include <vector>
#include <GL/glew.h>

#include "WaterFrameBuffers.h"
#include "glm/glm.hpp"

#include "WaterShader.h"
#include "WaterTile.h"
#include "../toolbox/RawModel.h"
#include "../toolbox/Loader.h"
#include "../../../core/Camera.h"

class WaterRenderer {
private:
    RawModel quad;
    WaterShader *shader; // Используем указатель, так как объект шейдера живет дольше рендера
    WaterFrameBuffers* fbos;

    void prepareRender(Camera &camera);

    void unbind();

    void setUpVAO(Loader &loader);

public:
    // Принимаем loader по ссылке, shader по указателю (или ссылке), projection по ссылке
    WaterRenderer(Loader &loader, WaterShader *shader, const glm::mat4 &projectionMatrix);
    WaterRenderer(Loader &loader, WaterShader *shader, const glm::mat4 &projectionMatrix, WaterFrameBuffers* fbos);


    void render(const std::vector<WaterTile> &water, Camera &camera);
};

#endif // WATER_RENDERER_H
