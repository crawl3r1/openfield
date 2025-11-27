#version 400 core

// ❗ ДОБАВЛЕНА ЯВНАЯ ЛОКАЦИЯ (индекс 0)
layout(location = 0) in vec2 position;

out vec2 textureCoords;

uniform mat4 projectionMatrix;
uniform mat4 viewMatrix;
uniform mat4 modelMatrix;

void main(void) {
    vec4 worldPosition = modelMatrix * vec4(position.x, 0.0, position.y, 1.0);

    gl_ClipDistance[0] = 12;

    gl_Position = projectionMatrix * viewMatrix * worldPosition;

    // Используем мировые X и Z, масштабированные по размеру плитки (60.0).
    // Это гарантирует, что текстура будет стационарной в мире.
    float TILE_SCALE = 60.0;
    textureCoords = worldPosition.xz / TILE_SCALE;

    // ... (дальнейший код для moveFactor из предыдущего ответа)
}