#version 330 core
layout (location = 0) in vec4 aPos;         // Локальная позиция вершины (x, y, z, 1.0)
layout (location = 1) in vec2 aUV;          // UV координаты (0..1)
layout (location = 2) in vec4 aInstancePosXYZW; // Pos.xyz и Rotation.w
layout (location = 3) in vec2 aInstanceUV;      // Wind map UV (для семплирования шума)

out VS_OUT {
    vec2 uv;
    vec4 worldPos;
    float noiseVal;
    float HeightFactor; // Высота вершины от 0.0 до 1.0 (для градиента)
} vs_out;

uniform mat4 view;
uniform mat4 projection;
uniform float time;

// Текстуры и параметры, загружаемые из C++
uniform sampler2D _WindTex;
uniform float _Scale;       // Общий масштаб/высота
uniform float _Droop;       // Статический изгиб
uniform float windStrength; // Сила ветра
uniform float windSpeed;    // Скорость анимации ветра
uniform float windScale;    // Масштаб волн ветра (тайлинг шума)

// --- Helper Functions ---

// Простая функция хэширования (для детерминированной случайности)
float randHash(float seed) {
    return fract(sin(seed * 78.233) * 43758.5453);
}

// Вращение вокруг оси Y
mat4 RotateY(float angle) {
    float s = sin(angle);
    float c = cos(angle);
    return mat4(
    vec4(c, 0, s, 0),
    vec4(0, 1, 0, 0),
    vec4(-s, 0, c, 0),
    vec4(0, 0, 0, 1)
    );
}

// Вращение вокруг оси X (для начального положения квада)
mat4 RotateX(float angle) {
    float s = sin(angle);
    float c = cos(angle);
    return mat4(
    vec4(1, 0, 0, 0),
    vec4(0, c, -s, 0),
    vec4(0, s, c, 0),
    vec4(0, 0, 0, 1)
    );
}


void main() {
    // 1. Извлечение инстансных данных
    vec4 grassPosition = aInstancePosXYZW; // xyz=World Pos, w=Rotation Angle
    float rotationAngle = grassPosition.w;

    // Высота вершины от 0.0 до 1.0. У нас квад высотой 2.0 (см. C++), поэтому делим на 2.0
    float h = clamp(aPos.y / 2.0, 0.0, 1.0);
    vs_out.HeightFactor = h;
    vs_out.uv = aUV;

    // 2. Хэширование и Направление
    float idHash = randHash(abs(grassPosition.x * 10000.0 + grassPosition.y * 100.0 + grassPosition.z * 0.05 + 2.0));
    idHash = randHash(idHash * 100000.0);

    // Статическое направление для Droop
    vec3 staticDir = normalize(vec3(sin(rotationAngle), 0.0, cos(rotationAngle)));

    // 3. Локальные трансформации (поворот, чтобы квад стоял вертикально)
    vec4 localPosition = RotateX(radians(90.0)) * aPos;
    // Случайный поворот вокруг Y
    localPosition = RotateY(rotationAngle) * localPosition;

    // 4. Масштабирование и Статический Изгиб (Droop)
    // Трава тоньше на верхушке (h*h*h)
    localPosition.y += _Scale * h * h * h;

    // Применяем Droop (изгиб) только к верхней части (h*h)
    localPosition.xz += _Droop * mix(0.5, 1.0, idHash) * (h * h * _Scale) * staticDir.xz;

    // 5. Анимация Ветра
    // Семплируем WindTex, используя инстансные UV, смещенные по времени
    vec2 windUV = aInstanceUV.xy * windScale + vec2(time * windSpeed * 0.1);
    float windSample = texture(_WindTex, windUV).r;

    // Сила ветра (преобразуем 0..1 в -1..1)
    float windForce = (windSample * 2.0 - 1.0) * windStrength;

    // Применяем изгиб от ветра, увеличивающийся с высотой (h*h)
    float swayVariance = mix(0.8, 1.0, idHash);
    localPosition.xz += windForce * swayVariance * (h * h) * staticDir.xz;

    // 6. Финальная позиция в мире
    vec4 worldPosition = vec4(grassPosition.xyz + localPosition.xyz, 1.0);
    vs_out.worldPos = worldPosition;
    vs_out.noiseVal = windSample; // Передаем значение шума для потенциального использования в frag

    // 7. Проекция
    gl_Position = projection * view * worldPosition;
}