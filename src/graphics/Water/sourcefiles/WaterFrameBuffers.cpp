#include "../headers/WaterFrameBuffers.h"

// --- Конструктор / Деструктор ---

WaterFrameBuffers::WaterFrameBuffers() {
    std::cout << "Initialising Water FBOs..." << std::endl;
    initialiseReflectionFrameBuffer();
    initialiseRefractionFrameBuffer();
}

WaterFrameBuffers::~WaterFrameBuffers() {
    // ❗ Очистка FBO для Отражения a
    if (reflectionFrameBuffer) glDeleteFramebuffers(1, &reflectionFrameBuffer);
    if (reflectionTexture) glDeleteTextures(1, &reflectionTexture);
    if (reflectionDepthBuffer) glDeleteRenderbuffers(1, &reflectionDepthBuffer);

    // ❗ Очистка FBO для Преломления
    if (refractionFrameBuffer) glDeleteFramebuffers(1, &refractionFrameBuffer);
    if (refractionTexture) glDeleteTextures(1, &refractionTexture);
    if (refractionDepthTexture) glDeleteTextures(1, &refractionDepthTexture);
    std::cout << "Water FBOs cleaned up." << std::endl;
}

// --- Инициализация FBO ---

void WaterFrameBuffers::initialiseReflectionFrameBuffer() {
    reflectionFrameBuffer = createFrameBuffer();
    reflectionTexture = createTextureAttachment(REFLECTION_WIDTH, REFLECTION_HEIGHT);
    reflectionDepthBuffer = createDepthBufferAttachment(REFLECTION_WIDTH, REFLECTION_HEIGHT);
    // Проверка статуса FBO
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Reflection FBO is not complete!" << std::endl;
    }
    // Здесь мы не можем вызвать unbind, так как нам нужно знать размер Display (main.cpp)
    unbindCurrentFrameBuffer(1920, 1200);
}

void WaterFrameBuffers::initialiseRefractionFrameBuffer() {
    refractionFrameBuffer = createFrameBuffer();
    refractionTexture = createTextureAttachment(REFRACTION_WIDTH, REFRACTION_HEIGHT);
    refractionDepthTexture = createDepthTextureAttachment(REFRACTION_WIDTH, REFRACTION_HEIGHT);
    // Проверка статуса FBO
     if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Refraction FBO is not complete!" << std::endl;
    }
    // Здесь мы не можем вызвать unbind, так как нам нужно знать размер Display (main.cpp)
    unbindCurrentFrameBuffer(1920, 1200);
}


// --- Методы привязки ---

void WaterFrameBuffers::bindReflectionFrameBuffer() {
    bindFrameBuffer(reflectionFrameBuffer, REFLECTION_WIDTH, REFLECTION_HEIGHT);
}

void WaterFrameBuffers::bindRefractionFrameBuffer() {
    bindFrameBuffer(refractionFrameBuffer, REFRACTION_WIDTH, REFRACTION_HEIGHT);
}

void WaterFrameBuffers::unbindCurrentFrameBuffer(int displayWidth, int displayHeight) {
    // Возвращаемся к стандартному фреймбуферу (0)
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    // Устанавливаем область просмотра на размер главного окна
    glViewport(0, 0, displayWidth, displayHeight);
}


// --- Низкоуровневые FBO-функции ---

void WaterFrameBuffers::bindFrameBuffer(unsigned int frameBuffer, int width, int height) {
    // Убеждаемся, что текстура не привязана к GL_TEXTURE_2D, чтобы избежать ошибок
    glBindTexture(GL_TEXTURE_2D, 0);
    // Привязываем FBO
    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
    // Устанавливаем область просмотра на размер текстуры FBO
    glViewport(0, 0, width, height);
}

unsigned int WaterFrameBuffers::createFrameBuffer() {
    unsigned int frameBuffer;
    glGenFramebuffers(1, &frameBuffer);
    // Создаем и привязываем фреймбуфер
    glBindFramebuffer(GL_FRAMEBUFFER, frameBuffer);
    // Указываем, что всегда будем рендерить в color attachment 0
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    return frameBuffer;
}

// --- Приложения (Attachments) ---

unsigned int WaterFrameBuffers::createTextureAttachment(int width, int height) {
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Создаем пустую RGB-текстуру
    // GL_RGB (внутренний формат), GL_RGB (формат данных), GL_UNSIGNED_BYTE (тип)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

    // Параметры фильтрации
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    // Прикрепляем текстуру к текущему FBO
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);

    return texture;
}

unsigned int WaterFrameBuffers::createDepthTextureAttachment(int width, int height) {
    unsigned int texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Создаем пустую глубину как текстуру. GL_DEPTH_COMPONENT32 для высокой точности.
    // GL_DEPTH_COMPONENT (формат данных), GL_FLOAT (тип)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT32, width, height, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

    // Параметры фильтрации
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    // Прикрепляем текстуру к текущему FBO
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, texture, 0);

    return texture;
}

unsigned int WaterFrameBuffers::createDepthBufferAttachment(int width, int height) {
    unsigned int depthBuffer;
    glGenRenderbuffers(1, &depthBuffer);
    glBindRenderbuffer(GL_RENDERBUFFER, depthBuffer);

    // Хранилище RenderBuffer (только для FBO отражения)
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, width, height);

    // Прикрепляем RenderBuffer к текущему FBO
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthBuffer);

    return depthBuffer;
}