#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTex;

out vec2 TexCoords;
out vec3 WorldPos;       // после model и волн
out vec3 BaseWorldPos;   // после волн, до model — для террейна и берега
out vec3 Normal;
out mat3 TBN;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform float time;
uniform float waterHeight;

// Gerstner wave (только высота)
struct Wave {
    vec2 dir;
    float amplitude;
    float wavelength;
    float speed;
    float steepness;
};

// параметры волн
Wave w0 = Wave(vec2(1.0, 0.3), 0.55, 160.0, 0.8, 0.22);
Wave w1 = Wave(vec2(0.4, 0.8), 0.40, 90.0, 1.1, 0.28);
Wave w2 = Wave(vec2(-0.7, 0.5), 0.25, 65.0, 1.4, 0.32);

// волны только по Y
float applyWaveHeight(vec2 posXZ, Wave w)
{
    float k = 2.0 * 3.14159 / w.wavelength;
    float c = sqrt(9.81 / k);
    vec2 d = normalize(w.dir);
    float f = k * (dot(d, posXZ) - c * time * w.speed);
    return w.amplitude * sin(f);
}

// производная по XZ для нормали
vec3 waveNormal(vec2 posXZ)
{
    vec3 t = vec3(1,0,0);
    vec3 b = vec3(0,0,1);

    Wave waves[3] = Wave[](w0, w1, w2);

    float dx = 0.0;
    float dz = 0.0;

    for(int i=0; i<3; ++i)
    {
        float k = 2.0 * 3.14159 / waves[i].wavelength;
        vec2 d = normalize(waves[i].dir);
        float c = sqrt(9.81 / k);
        float f = k * (dot(d, posXZ) - c * time * waves[i].speed);
        dx += -d.x * waves[i].amplitude * k * cos(f);
        dz += -d.y * waves[i].amplitude * k * cos(f);
    }

    vec3 n = normalize(vec3(dx, 1.0, dz));
    return n;
}

void main()
{
    // XZ в мировых координатах, фиксированная высота
    vec3 pos = vec3(aPos.x, waterHeight, aPos.z);

    // Y с волнами
    pos.y += applyWaveHeight(pos.xz, w0);
    pos.y += applyWaveHeight(pos.xz, w1);
    pos.y += applyWaveHeight(pos.xz, w2);

    BaseWorldPos = pos;
    Normal = waveNormal(pos.xz);
    TBN = mat3(vec3(1,0,0), vec3(0,0,1), Normal); // упрощенно

    WorldPos = vec4(pos,1.0).xyz;

    TexCoords = aTex * 60.0;

    gl_Position = projection * view * vec4(WorldPos, 1.0);
}
