#pragma once
#include <GL/glew.h>
#include <iostream>

class WaterFrameBuffers {
public:
    // --- Константы ---
    // Учитывая, что вы используете Renderer::SCR_WIDTH/SCR_HEIGHT (1280x720)
    // эти константы будут определены как static constexpr
    static constexpr int REFLECTION_WIDTH = 320;
    static constexpr int REFLECTION_HEIGHT = 180;

    // Используем стандартное разрешение экрана для преломления
    // Если ваш Renderer имеет 1280x720, то используем их как динамические
    // ИЛИ как константы, как здесь:
    static constexpr int REFRACTION_WIDTH = 1280;
    static constexpr int REFRACTION_HEIGHT = 720;


private:
    // --- Идентификаторы FBO для Отражения (Reflection) ---
    unsigned int reflectionFrameBuffer = 0;
    unsigned int reflectionTexture = 0;
    unsigned int reflectionDepthBuffer = 0; // RenderBuffer

    // --- Идентификаторы FBO для Преломления (Refraction) ---
    unsigned int refractionFrameBuffer = 0;
    unsigned int refractionTexture = 0;
    unsigned int refractionDepthTexture = 0; // Texture

public:
    WaterFrameBuffers();
    ~WaterFrameBuffers(); // Деструктор для очистки ресурсов

    // --- Методы привязки ---
    void bindReflectionFrameBuffer(); // FBO для отражения
    void bindRefractionFrameBuffer(); // FBO для преломления
    void unbindCurrentFrameBuffer(int displayWidth, int displayHeight); // Переключение на главный фреймбуфер

    // --- Геттеры текстур ---
    unsigned int getReflectionTexture() const { return reflectionTexture; }
    unsigned int getRefractionTexture() const { return refractionTexture; }
    unsigned int getRefractionDepthTexture() const { return refractionDepthTexture; }

private:
    // --- Методы инициализации ---
    void initialiseReflectionFrameBuffer();
    void initialiseRefractionFrameBuffer();

    // --- Низкоуровневые FBO-функции ---
    unsigned int createFrameBuffer();
    void bindFrameBuffer(unsigned int frameBuffer, int width, int height);

    // Приложения (Attachments)
    unsigned int createTextureAttachment(int width, int height);
    unsigned int createDepthTextureAttachment(int width, int height);
    unsigned int createDepthBufferAttachment(int width, int height); // Renderbuffer
};