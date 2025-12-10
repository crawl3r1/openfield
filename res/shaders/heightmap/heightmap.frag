#version 330 core
out vec4 FragColor;

// --- Input data ---
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in mat3 TBN;

// --- Uniforms ---
uniform vec3 ViewPos;

// --- Grass Material ---
uniform sampler2D grass_albedoMap;
uniform sampler2D grass_normalMap;
uniform bool grass_useARM;
uniform sampler2D grass_armMap;
uniform sampler2D grass_aoMap;
uniform sampler2D grass_roughnessMap;
uniform sampler2D grass_metallicMap;

// --- Rock Material ---
uniform sampler2D rock_albedoMap;
uniform sampler2D rock_normalMap;
uniform bool rock_useARM;
uniform sampler2D rock_armMap;
uniform sampler2D rock_aoMap;
uniform sampler2D rock_roughnessMap;
uniform sampler2D rock_metallicMap;

// --- IBL ---
struct IBL {
    samplerCube irradianceMap;
    samplerCube prefilterMap;
    sampler2D   brdfLUT;
};
uniform IBL ibl;

// --- Point lights ---
uniform vec3 lightPositions[4];
uniform vec3 lightColors[4];

// --- Directional light (Sun) ---
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;

const float PI = 3.14159265359;

// -----------------------------------------------------------------------------
// Fast Triplanar Sampling
// -----------------------------------------------------------------------------
vec3 triplanarBlend(vec3 normal) {
    vec3 blend = abs(normal);
    blend = blend / (blend.x + blend.y + blend.z + 0.001);
    return blend;
}

vec3 sampleTriplanar(sampler2D tex, vec3 pos, vec3 blend, float scale) {
    vec3 x = texture(tex, pos.zy * scale).rgb;
    vec3 y = texture(tex, pos.xz * scale).rgb;
    vec3 z = texture(tex, pos.xy * scale).rgb;
    return x * blend.x + y * blend.y + z * blend.z;
}

float sampleTriplanarScalar(sampler2D tex, vec3 pos, vec3 blend, float scale) {
    float x = texture(tex, pos.zy * scale).r;
    float y = texture(tex, pos.xz * scale).r;
    float z = texture(tex, pos.xy * scale).r;
    return x * blend.x + y * blend.y + z * blend.z;
}

// Simplified normal mapping
vec3 triplanarNormal(sampler2D normalMap, vec3 pos, vec3 worldNormal, vec3 blend, float scale) {
    vec3 nx = texture(normalMap, pos.zy * scale).rgb * 2.0 - 1.0;
    vec3 ny = texture(normalMap, pos.xz * scale).rgb * 2.0 - 1.0;
    vec3 nz = texture(normalMap, pos.xy * scale).rgb * 2.0 - 1.0;

    vec3 tn = nx * blend.x + ny * blend.y + nz * blend.z;
    return normalize(worldNormal + tn * 0.3);
}

// -----------------------------------------------------------------------------
// Simplified PBR (Optimized)
// -----------------------------------------------------------------------------
float D_GGX(float NdotH, float roughness) {
    float a2 = roughness * roughness;
    float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d);
}

float G_SchlickGGX(float NdotV, float roughness) {
    float k = roughness * roughness * 0.5;
    return NdotV / (NdotV * (1.0 - k) + k);
}

vec3 F_Schlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// -----------------------------------------------------------------------------
// Main Shader
// -----------------------------------------------------------------------------
void main() {
    // Calculate blend weights once
    vec3 blend = triplanarBlend(Normal);

    // Material scales
    const float grassScale = 0.01;
    const float rockScale = 0.01;

    // Sample grass material
    vec3 grassAlbedo = sampleTriplanar(grass_albedoMap, FragPos, blend, grassScale);
    vec3 grassNormal = triplanarNormal(grass_normalMap, FragPos, Normal, blend, grassScale);

    float grassAO, grassRough, grassMetal;
    if (grass_useARM) {
        vec3 arm = sampleTriplanar(grass_armMap, FragPos, blend, grassScale);
        grassAO = arm.r;
        grassRough = arm.g;
        grassMetal = arm.b;
    } else {
        grassAO = sampleTriplanarScalar(grass_aoMap, FragPos, blend, grassScale);
        grassRough = sampleTriplanarScalar(grass_roughnessMap, FragPos, blend, grassScale);
        grassMetal = sampleTriplanarScalar(grass_metallicMap, FragPos, blend, grassScale);
    }

    // Sample rock material
    vec3 rockAlbedo = sampleTriplanar(rock_albedoMap, FragPos, blend, rockScale);
    vec3 rockNormal = triplanarNormal(rock_normalMap, FragPos, Normal, blend, rockScale);

    float rockAO, rockRough, rockMetal;
    if (rock_useARM) {
        vec3 arm = sampleTriplanar(rock_armMap, FragPos, blend, rockScale);
        rockAO = arm.r;
        rockRough = arm.g;
        rockMetal = arm.b;
    } else {
        rockAO = sampleTriplanarScalar(rock_aoMap, FragPos, blend, rockScale);
        rockRough = sampleTriplanarScalar(rock_roughnessMap, FragPos, blend, rockScale);
        rockMetal = sampleTriplanarScalar(rock_metallicMap, FragPos, blend, rockScale);
    }

    // Blend materials based on slope and height
    float slope = 1.0 - Normal.y;
    float height = FragPos.y;

    float slopeFactor = smoothstep(1.25, 2.5, slope);
    float heightFactor = smoothstep(10.0, 50.0, height);
    float blend_mat = clamp(max(slopeFactor, heightFactor * 0.9), 0.0, 1.0);

    // Add noise variation to blend
    float noise = fract(sin(dot(FragPos.xz, vec2(12.9898, 78.233))) * 43758.5453);
    blend_mat = clamp(blend_mat + (noise - 0.5) * 0.12, 0.0, 1.0);

    // Final material properties
    vec3 albedo = mix(grassAlbedo, rockAlbedo, blend_mat);
    vec3 N = normalize(mix(grassNormal, rockNormal, blend_mat));
    float ao = mix(grassAO, rockAO, blend_mat);
    float roughness = clamp(mix(grassRough, rockRough, blend_mat), 0.15, 1.0);
    float metallic = mix(grassMetal, rockMetal, blend_mat) * 0.1;

    // Apply gamma correction to albedo
    albedo = pow(albedo, vec3(2.2)) * 1.1;

    // View and lighting vectors
    vec3 V = normalize(ViewPos - FragPos);
    vec3 L = normalize(-dirLight.direction);
    vec3 H = normalize(V + L);

    // PBR calculations
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.001);
    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);

    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    // Cook-Torrance BRDF
    float D = D_GGX(NdotH, roughness);
    float G = G_SchlickGGX(NdotV, roughness) * G_SchlickGGX(NdotL, roughness);
    vec3 F = F_Schlick(VdotH, F0);

    vec3 specular = (D * G * F) / (4.0 * NdotV * NdotL + 0.001);
    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);

    // Direct lighting (sun)
    vec3 Lo = (kD * albedo / PI + specular) * dirLight.diffuse * NdotL;

    // Add point lights (optional, for nearby detail)
    for (int i = 0; i < 4; ++i) {
        float dist = length(lightPositions[i] - FragPos);
        if (dist < 150.0) {
            vec3 L_point = normalize(lightPositions[i] - FragPos);
            vec3 H_point = normalize(V + L_point);
            vec3 radiance = lightColors[i] / (dist * dist);

            float NdotL_p = max(dot(N, L_point), 0.0);
            float NdotH_p = max(dot(N, H_point), 0.0);
            float VdotH_p = max(dot(V, H_point), 0.0);

            float D_p = D_GGX(NdotH_p, roughness);
            float G_p = G_SchlickGGX(NdotV, roughness) * G_SchlickGGX(NdotL_p, roughness);
            vec3 F_p = F_Schlick(VdotH_p, F0);

            vec3 spec_p = (D_p * G_p * F_p) / (4.0 * NdotV * NdotL_p + 0.001);
            vec3 kD_p = (vec3(1.0) - F_p) * (1.0 - metallic);

            Lo += (kD_p * albedo / PI + spec_p) * radiance * NdotL_p;
        }
    }

    // Ambient lighting (IBL + sun ambient)
    vec3 irradiance = texture(ibl.irradianceMap, N).rgb * 3.0;
    vec3 ambient = (irradiance * albedo + dirLight.ambient * albedo) * ao;

    // Combine
    vec3 color = ambient + Lo;

    // Tone mapping and gamma correction
    color = color * 1.3;
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = vec4(color, 1.0);
}