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

// --- Текстуры для Травы (Layer 1 - Grass) ---
uniform sampler2D albedoMap;
uniform sampler2D normalMap;
uniform sampler2D armMap;

// --- Текстуры для Камня (Layer 2 - Rock) ---
uniform sampler2D albedoMapRock;
uniform sampler2D normalMapRock;
uniform sampler2D armMapRock;

uniform sampler2D macroMap; // <-- НОВАЯ МАКРО-ТЕКСТУРА

struct IBL {
    samplerCube irradianceMap;
    samplerCube prefilterMap;
    sampler2D brdfLUT;
};
uniform IBL ibl;

uniform vec3 lightPositions[4];
uniform vec3 lightColors[4];

uniform float lod;  // 0.0 = full detail, 1.0 = low detail

const float PI = 3.14159265359;
const float EXPONENT = 4.0; // Константа для плавности трипланарного перехода

// -----------------------------------------------------------------------------
// ФУНКЦИИ УСТРАНЕНИЯ ТАЙЛИНГА (Anti-Tiling)
// -----------------------------------------------------------------------------

// ВАША ФУНКЦИЯ ХЕШИРОВАНИЯ
vec4 hash4( vec2 p ) {
    return fract(sin(vec4( 1.0+dot(p,vec2(37.0,17.0)),
                     2.0+dot(p,vec2(11.0,47.0)),
                     3.0+dot(p,vec2(41.0,29.0)),
                     4.0+dot(p,vec2(23.0,31.0))))*103.0);
}

// 4-Sample No-Tile (Дорогой, но без швов)
vec4 textureNoTile( sampler2D samp, in vec2 uv )
{
    vec2 iuv = floor( uv );
    vec2 fuv = fract( uv );

    vec4 ofa = hash4( iuv + vec2(0.0,0.0) );
    vec4 ofb = hash4( iuv + vec2(1.0,0.0) );
    vec4 ofc = hash4( iuv + vec2(0.0,1.0) );
    vec4 ofd = hash4( iuv + vec2(1.0,1.0) );

    vec2 ddx = dFdx( uv );
    vec2 ddy = dFdy( uv );

    ofa.zw = sign(ofa.zw-0.5);
    ofb.zw = sign(ofb.zw-0.5);
    ofc.zw = sign(ofc.zw-0.5);
    ofd.zw = sign(ofd.zw-0.5);

    vec2 uva = uv*ofa.zw + ofa.xy; vec2 ddxa = ddx*ofa.zw; vec2 ddya = ddy*ofa.zw;
    vec2 uvb = uv*ofb.zw + ofb.xy; vec2 ddxb = ddx*ofb.zw; vec2 ddyb = ddy*ofb.zw;
    vec2 uvc = uv*ofc.zw + ofc.xy; vec2 ddxc = ddx*ofc.zw; vec2 ddyc = ddy*ofc.zw;
    vec2 uvd = uv*ofd.zw + ofd.xy; vec2 ddxd = ddx*ofd.zw; vec2 ddyd = ddy*ofd.zw;

    // Увеличенная область смешивания для устранения швов
    vec2 b = smoothstep(0.15, 0.85, fuv);

    return mix( mix( textureGrad( samp, uva, ddxa, ddya ),
                     textureGrad( samp, uvb, ddxb, ddyb ), b.x ),
                mix( textureGrad( samp, uvc, ddxc, ddyc ),
                     textureGrad( samp, uvd, ddxd, ddyd ), b.x), b.y );
}

// -----------------------------------------------------------------------------
// ФУНКЦИИ СЭМПЛИНГА
// -----------------------------------------------------------------------------

// Дешевый Triplanar (1-Sample) для ARM/Normal - БЕЗ Анти-тайлинга
vec3 SampleTriplanarTextureSimple(sampler2D tex, vec3 normal, vec3 pos, float exponent)
{
    float mXY = pow(abs(normal.z), exponent);
    float mXZ = pow(abs(normal.y), exponent);
    float mYZ = pow(abs(normal.x), exponent);
    float total = 1.0 / (mXY + mXZ + mYZ);
    mXY *= total;
    mXZ *= total;
    mYZ *= total;

    // Используем простой texture() - 3 выборки
    vec3 colXZ = texture(tex, pos.xz).rgb;
    vec3 colXY = texture(tex, pos.xy).rgb;
    vec3 colYZ = texture(tex, pos.yz).rgb;

    return colXZ * mXZ + colXY * mXY + colYZ * mYZ;
}


// Условный Triplanar (для Albedo) - с LOD-оптимизацией
vec3 SampleTriplanarTexture(sampler2D tex, vec3 normal, vec3 pos, float exponent)
{
    float mXY = pow(abs(normal.z), exponent);
    float mXZ = pow(abs(normal.y), exponent);
    float mYZ = pow(abs(normal.x), exponent);
    float total = 1.0 / (mXY + mXZ + mYZ);
    mXY *= total;
    mXZ *= total;
    mYZ *= total;

    vec3 colXZ, colXY, colYZ;

    // LOD-переключение (0.5-0.6 - оптимально для качества/скорости)
    if (lod < 0.6) {
        // БЛИЗКО: Используем дорогую функцию без швов (12 выборок)
        colXZ = textureNoTile(tex, pos.xz).rgb;
        colXY = textureNoTile(tex, pos.xy).rgb;
        colYZ = textureNoTile(tex, pos.yz).rgb;
    } else {
        // ДАЛЕКО: Используем самую дешевую функцию (3 выборки)
        colXZ = texture(tex, pos.xz).rgb;
        colXY = texture(tex, pos.xy).rgb;
        colYZ = texture(tex, pos.yz).rgb;
    }

    return colXZ * mXZ + colXY * mXY + colYZ * mYZ;
}

// -----------------------------------------------------------------------------
// PBR вспомогательные функции (без изменений)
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
    p = p * p * p * p * p;
    return F0 + r * p;
}


// -----------------------------------------------------------------------------
// Основной шейдер
// -----------------------------------------------------------------------------
void main()
{
    // ----- Параметр тайлинга -----
    float tiling = mix(0.01, 1.0, lod);
    vec3 pos = FragPos * tiling;

    // ----- Макро-текстура -----
    // Используем очень крупный масштаб для модуляции Albedo
    float macroTiling = 0.005; // Крупнее, чтобы не было тайлинга макро-текстуры
    vec3 posMacro = FragPos.xyz * macroTiling;
    // Сэмплим только по XY для скорости
    vec3 macroColor = texture(macroMap, posMacro.xy).rgb;


    // ---------------------------------------------------------------------
    // 1. Сэмплирование ДВУХ материалов (с LOD-оптимизацией)
    // ---------------------------------------------------------------------

    // Material 1: Трава (Grass)
    vec3 albedoGrass = SampleTriplanarTexture(albedoMap, Normal, pos, EXPONENT); // Дорого
    vec3 armGrass = SampleTriplanarTextureSimple(armMap, Normal, pos, EXPONENT);   // Дешево
    vec3 normalGrass = vec3(0.0);

    // Material 2: Камень/Скала (Rock)
    vec3 albedoRock = SampleTriplanarTexture(albedoMapRock, Normal, pos, EXPONENT); // Дорого
    vec3 armRock = SampleTriplanarTextureSimple(armMapRock, Normal, pos, EXPONENT);  // Дешево
    vec3 normalRock = vec3(0.0);

    // Normal Map активируем только близко (и используем дешевый сэмплер)
    if (lod < 0.5) {
        normalGrass = SampleTriplanarTextureSimple(normalMap, Normal, pos, EXPONENT) * 2.0 - 1.0;
        normalRock = SampleTriplanarTextureSimple(normalMapRock, Normal, pos, EXPONENT) * 2.0 - 1.0;
    }

    // ---------------------------------------------------------------------
    // 2. Расчет коэффициента смешивания
    // ---------------------------------------------------------------------
    // Более резкие переходы по склону, более плавные по высоте
    float slopeWeight = smoothstep(0.4, 0.9, Slope);
    float heightWeight = smoothstep(15.0, 30.0, Height);
    float mixFactor = max(slopeWeight, heightWeight);

    // ---------------------------------------------------------------------
    // 3. Финальное смешивание PBR-параметров
    // ---------------------------------------------------------------------
    vec3 baseAlbedo = mix(albedoGrass, albedoRock, mixFactor);
    vec3 arm = mix(armGrass, armRock, mixFactor);
    vec3 tangentNormal = mix(normalGrass, normalRock, mixFactor);

    // ----- PBR параметры -----
    float roughness = clamp(arm.g, 0.85, 1.0);
    float metallic = arm.b * 0.1;
    float ao = arm.r;
    vec3 albedo = baseAlbedo * baseAlbedo * 1.1;

    // ----- Применение Макро-вариации -----
    float macroFactor = mix(0.9, 1.1, macroColor.r);
    albedo *= macroFactor; // Модулируем финальный Albedo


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
        vec3 radiance = lightColors[i] / (dist * dist);

        float NDF = DistributionGGX(N, H, roughness);
        float G = GeometrySmith(N, V, L, k);
        vec3 F = fresnelSchlickRoughness(max(dot(H, V), 0.0), F0, roughness);

        vec3 specular = (NDF * G * F) /
        (4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001);

        vec3 kS = F;
        vec3 kD = (1.0 - kS) * (1.0 - metallic);

        Lo += (kD * albedo / PI + specular) * radiance * max(dot(N, L), 0.0);
    }

    // ----- IBL + Финальный цвет -----
    vec3 irradiance = texture(ibl.irradianceMap, N).rgb * 3.0;
    vec3 diffuse = irradiance * albedo;
    vec3 ambient = diffuse * ao;
    vec3 color = ambient + Lo;

    // ----- Тональная компрессия -----
    color *= 1.5;
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(0.4545));

    FragColor = vec4(color, 1.0);
}