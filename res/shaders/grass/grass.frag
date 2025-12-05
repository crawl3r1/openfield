#version 330 core
out vec4 FragColor;

in VS_OUT {
    vec2 uv;
    vec4 worldPos;
    float noiseVal;
    float HeightFactor;
} fs_in;

// Текстуры и параметры
uniform sampler2D grassMask; // Текстура-маска для формы травинки
uniform vec4 _Albedo1;      // Цвет у корня
uniform vec4 _Albedo2;      // Цвет на середине
uniform vec4 _TipColor;     // Цвет для блика на кончике
uniform vec4 _AOColor;      // Цвет для Ambient Occlusion (затенение)

// Освещение и туман
uniform vec3 _WorldSpaceLightDir; // Направление света (вектор)
uniform vec3 _WorldSpaceCameraPos; // Позиция камеры
uniform float _Scale;             // Масштаб (для tip highlight)
uniform vec4 _FogColor;
uniform float _FogDensity;
uniform float _FogOffset;

void main() {
    // 1. Alpha Clipping (Отсечение по форме травинки)
    // Проверяем альфа-канал маски. Если трава не белая, используйте .r
    float alpha = texture(grassMask, fs_in.uv).a;
    if (alpha < 0.5)
    discard;

    // 2. Расчет освещения (простое вертикальное освещение)
    // Лайт смотрит на (0, 1, 0)
    float ndotl = clamp(dot(_WorldSpaceLightDir, normalize(vec3(0.0, 1.0, 0.0))), 0.0, 1.0);

    // 3. Градиентный цвет (смешивание Albedo1 и Albedo2 по высоте)
    vec4 col = mix(_Albedo1, _Albedo2, fs_in.HeightFactor);

    // 4. Ambient Occlusion (AO)
    // AO сильнее у корня (когда HeightFactor близок к 0)
    vec4 ao = mix(_AOColor, vec4(1.0), fs_in.HeightFactor);

    // 5. Блик на кончике (Tip Highlight)
    // Сильный блик на самом верху (усиление за счет HeightFactor*HeightFactor)
    vec4 tip = mix(vec4(0.0), _TipColor, fs_in.HeightFactor * fs_in.HeightFactor * (1.0 + _Scale));

    // 6. Финальный цвет
    // Цвет = (Градиент + Блик) * Освещение * AO
    vec4 grassColor = (col + tip) * ndotl * ao;

    // --- Туман (Quadratic Fog) ---

    float viewDistance = length(_WorldSpaceCameraPos - fs_in.worldPos.xyz);

    // Константа sqrt(log(2)) ≈ 0.83255
    const float DENSITY_CONST = 0.83255;

    // Расчет коэффициента тумана
    float fogFactor = (_FogDensity / DENSITY_CONST) * (max(0.0, viewDistance - _FogOffset));

    // Применение квадратичного ослабления (быстрое нарастание тумана)
    fogFactor = exp2(-fogFactor * fogFactor);

    // Финальный цвет: смешиваем Цвет тумана и Цвет травы
    FragColor = mix(_FogColor, grassColor, fogFactor);
}