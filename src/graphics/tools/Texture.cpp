// Texture.cpp
#include <GL/glew.h>
#include "Texture.h"
#include "stb_image.h"
#include <iostream>
#include <string>

unsigned int TextureLoader::loadTexture(const std::string &path) {
    // Флип, если текстуры в исходнике вверх ногами
    stbi_set_flip_vertically_on_load(true);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrComponents, 0);
    if (!data) {
        std::cerr << "[TextureLoader] Failed to load texture: " << path << "\n";
        return 0;
    }

    GLenum format = GL_RGB;
    if (nrComponents == 1) format = GL_RED;
    else if (nrComponents == 3) format = GL_RGB;
    else if (nrComponents == 4) format = GL_RGBA;

    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // ВАЖНО: корректное выравнивание для нестандартной ширины (частая причина синих/повреждённых данных)
    // Если ширина в байтах не кратна 4, нужно установить 1.
    // Выставляем всегда 1 на всякий случай — безопасно и устраняет проблемы.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // internalFormat и format мы делаем одинаковыми — это убирает несоответствия между GPU.
    // Для HDR/float-текстур потребуется другая логика (GL_RGB16F + GL_FLOAT), но для обычных PNG/JPG этого достаточно.
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    // Параметры фильтрации/завёртки
    if (format == GL_RGBA) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    }

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Попробуем анизотропную фильтрацию, если доступна
    GLfloat maxAniso = 0.0f;
    glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
    if (maxAniso > 0.0f) {
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, maxAniso);
    }

    stbi_image_free(data);

    // Вернём текстуру (0 — ошибочная)
    return textureID;
}
