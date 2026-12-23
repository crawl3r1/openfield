#pragma once
#include <GL/glew.h>
#include <iostream>

class WaterFrameBuffers {
public:
    static constexpr int REFLECTION_WIDTH = 320;
    static constexpr int REFLECTION_HEIGHT = 180;

    static constexpr int REFRACTION_WIDTH = 1280;
    static constexpr int REFRACTION_HEIGHT = 720;


private:
    unsigned int reflectionFrameBuffer = 0;
    unsigned int reflectionTexture = 0;
    unsigned int reflectionDepthBuffer = 0; // RenderBuffer

    unsigned int refractionFrameBuffer = 0;
    unsigned int refractionTexture = 0;
    unsigned int refractionDepthTexture = 0;

public:
    WaterFrameBuffers();
    ~WaterFrameBuffers();

    void bindReflectionFrameBuffer();
    void bindRefractionFrameBuffer();
    void unbindCurrentFrameBuffer(int displayWidth, int displayHeight);

    unsigned int getReflectionTexture() const { return reflectionTexture; }
    unsigned int getRefractionTexture() const { return refractionTexture; }
    unsigned int getRefractionDepthTexture() const { return refractionDepthTexture; }

private:
    void initialiseReflectionFrameBuffer();
    void initialiseRefractionFrameBuffer();

    unsigned int createFrameBuffer();
    void bindFrameBuffer(unsigned int frameBuffer, int width, int height);

    unsigned int createTextureAttachment(int width, int height);
    unsigned int createDepthTextureAttachment(int width, int height);
    unsigned int createDepthBufferAttachment(int width, int height); // Renderbuffer
};