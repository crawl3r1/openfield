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
#include "../../../core/Window.h"

class WaterRenderer {
private:
    const std::string DUDV_MAP = "textures/water/dudv";
    const std::string NORMAL_MAP = "textures/water/normal";
    float WAVE_SPEED = 0.02f;

    RawModel quad;
    WaterShader *shader; // Используем указатель, так как объект шейдера живет дольше рендера
    WaterFrameBuffers* fbos;

    float moveFactor = 0;

    int dudvTexture;
    int normalMap;

    void prepareRender(Camera &camera, float deltaTime, Light *sun);
    void unbind();
    void setUpVAO(Loader &loader);

public:
    // Принимаем loader по ссылке, shader по указателю (или ссылке), projection по ссылке
    WaterRenderer(Loader &loader, WaterShader *shader, const glm::mat4 &projectionMatrix);
    WaterRenderer(Loader &loader, WaterShader *shader, const glm::mat4 &projectionMatrix, WaterFrameBuffers* fbos);


    void render(const std::vector<WaterTile> &water, Camera &camera, float deltaTime, Light* sun);
};

#endif // WATER_RENDERER_H
