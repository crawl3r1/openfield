#version 330 core
out vec4 FragColor;

// --- Входные данные ---
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in float Height;
in float Slope;
in mat3 TBN;

// --- Uniforms ---
uniform vec3 ViewPos;

// --- Текстуры для обоих режимов ---
uniform sampler2D albedoMap;
uniform sampler2D normalMap;

// --- ARM режим ---
uniform bool useARM;
uniform sampler2D armMap;

// --- Раздельный режим ---
uniform sampler2D aoMap;
uniform sampler2D roughnessMap;
uniform sampler2D metallicMap;

struct IBL {
    samplerCube irradianceMap;
    samplerCube prefilterMap;
    sampler2D   brdfLUT;
};
uniform IBL ibl;

uniform vec3 lightPositions[4];
uniform vec3 lightColors[4];

uniform float lod;  // 0.0 = full detail, 1.0 = low detail

const float PI = 3.14159265359;

// -----------------------------------------------------------------------------
// PBR вспомогательные функции (оптимизированы: меньше pow, clamp, max)
// -----------------------------------------------------------------------------
float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a2 = roughness * roughness;
    float NdotH = max(dot(N, H), 0.0);
    float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * denom * denom);
}

float GeometrySchlickGGX(float NdotV, float k)
{
    return NdotV / (NdotV * (1.0 - k) + k);
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float k)
{
    return GeometrySchlickGGX(max(dot(N, V), 0.0), k) *
    GeometrySchlickGGX(max(dot(N, L), 0.0), k);
}

vec3 fresnelSchlickRoughness(float cosTheta, vec3 F0, float roughness)
{
    vec3 r = max(vec3(1.0 - roughness), F0) - F0;
    float p = clamp(1.0 - cosTheta, 0.0, 1.0);
    p = p * p * p * p * p;  // pow(5) → 5 умножений
    return F0 + r * p;
}

// -----------------------------------------------------------------------------
// Основной шейдер
// -----------------------------------------------------------------------------
void main()
{
    // ----- UV с LOD (близко — детально, далеко — крупно) -----
    float tiling = mix(5.0, 20.0, lod);
    float offset = mix(0.01, 0.0, lod);
    vec2 uv = TexCoord * tiling + FragPos.xz * offset;

    // ----- Считывание текстур (Albedo и Normal всегда) -----
    vec3 baseAlbedo    = texture(albedoMap, uv).rgb;
    vec3 tangentNormal = vec3(0.0);
    if (lod < 0.5) {
        tangentNormal = texture(normalMap, uv).rgb * 2.0 - 1.0;
    }

    // ----- PBR параметры (ЛОГИКА ARM / РАЗДЕЛЬНЫЕ) -----
    float roughness;
    float metallic;
    float ao;

    if (useARM) {
        // ARM (Ambient Occlusion, Roughness, Metallic)
        vec3 arm = texture(armMap, uv).rgb;
        ao        = arm.r;
        roughness = arm.g;
        metallic  = arm.b;
    } else {
        // Раздельные текстуры
        // Если текстура не была загружена (ID=0), то в C++ она привязывается
        // к слоту, но выборка может вернуть некорректные данные или по умолчанию.
        // Здесь мы просто сэмплируем, полагаясь на логику привязки в C++.
        ao        = texture(aoMap, uv).r;
        roughness = texture(roughnessMap, uv).r;
        metallic  = texture(metallicMap, uv).r;
    }

    // ----- Применение базовых ограничений и модификаторов -----
    roughness = clamp(roughness, 0.85, 1.0);
    metallic  = metallic * 0.1;

    // Скалы — шершавее
    float rockFactor = max(smoothstep(0.3, 0.8, Slope),
                           smoothstep(10.0, 25.0, Height));
    roughness = mix(roughness, 0.95, rockFactor);

    vec3 albedo = baseAlbedo * baseAlbedo * 1.1;

    // ----- Нормаль (TBN fallback + LOD) -----
    vec3 N = normalize(Normal);
    if (lod < 0.5) {
        vec3 N_tangent = normalize(TBN * tangentNormal);
        float tbnDet = dot(cross(TBN[0], TBN[1]), TBN[2]);
        N = (abs(tbnDet) > 0.9) ? N_tangent : N;
    }

    vec3 V = normalize(ViewPos - FragPos);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    // ----- Прямое освещение -----
    vec3 Lo = vec3(0.0);
    float k = (roughness + 1.0);
    k = k * k / 8.0;

    for (int i = 0; i < 4; ++i)
    {
        vec3 L = normalize(lightPositions[i] - FragPos);
        vec3 H = normalize(V + L);

        float dist = length(lightPositions[i] - FragPos);
        vec3  radiance = lightColors[i] / (dist * dist);

        float NDF = DistributionGGX(N, H, roughness);
        float G   = GeometrySmith(N, V, L, k);
        vec3  F   = fresnelSchlickRoughness(max(dot(H, V), 0.0), F0, roughness);

        vec3  specular = (NDF * G * F) /
        (4.0 * max(dot(N, V), 0.0) *
        max(dot(N, L), 0.0) + 0.0001);

        vec3 kS = F;
        vec3 kD = (1.0 - kS) * (1.0 - metallic);

        Lo += (kD * albedo / PI + specular) * radiance * max(dot(N, L), 0.0);
    }

    // ----- IBL (specular отключён, только diffuse) -----
    vec3 irradiance = texture(ibl.irradianceMap, N).rgb * 3.0;
    vec3 diffuse    = irradiance * albedo;
    vec3 ambient    = diffuse * ao;

    vec3 color = ambient + Lo;

    // ----- Тональная компрессия -----
    color *= 1.5;
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(0.4545));  // 1/2.2

    FragColor = vec4(color, 1.0);
}