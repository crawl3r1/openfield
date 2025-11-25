#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 WorldPos;
in vec3 BaseWorldPos;
in vec3 Normal;
in mat3 TBN;

uniform sampler2D dudvMap;
uniform sampler2D normalMap;
uniform samplerCube prefilterMap;
uniform samplerCube irradianceMap;
uniform vec3 cameraPos;
uniform float time;
uniform float waterHeight;
uniform float waterLevelTolerance;
uniform vec3 sunDir;
uniform vec3 sunColor;

void main()
{
    vec3 viewDir = normalize(cameraPos - WorldPos);

    // dudv + нормали + foam
    vec2 dudv = texture(dudvMap, TexCoords + vec2(time * 0.05, -time * 0.04)).rg;
    dudv = (dudv * 2.0 - 1.0) * 0.03;
    vec2 uvDist = TexCoords * 4.0 + dudv;

    vec3 nSample = texture(normalMap, uvDist).rgb * 2.0 - 1.0;
    vec3 nWorld = normalize(TBN * nSample);
    vec3 finalNormal = normalize(mix(Normal, nWorld, 0.10));

    float foam = clamp(length(dudv) * 25.0 - 0.5, 0.0, 1.0);
    foam += pow(1.0 - max(dot(viewDir, finalNormal), 0.0), 6.0) * 0.7;
    foam = clamp(foam, 0.0, 1.0);

    // отражения, цвет воды, освещение
    vec3 R = reflect(-viewDir, finalNormal);
    vec3 reflection = textureLod(prefilterMap, R, 0.0).rgb;
    float fres = pow(1.0 - max(dot(viewDir, finalNormal), 0.0), 5.0);
    vec3 F = mix(vec3(0.02), reflection, fres);

    vec3 deep = vec3(0.0, 0.04, 0.08);
    vec3 shallow = vec3(0.0, 0.35, 0.45);
    float depthBlend = clamp((cameraPos.y - WorldPos.y) / 15.0, 0.0, 1.0);
    vec3 waterColor = mix(deep, shallow, depthBlend);

    float NdotL = max(dot(finalNormal, -sunDir), 0.0);
    vec3 diffuse = waterColor * sunColor * NdotL * 0.15;
    vec3 H = normalize(viewDir - sunDir);
    float spec = pow(max(dot(finalNormal, H), 0.0), 150.0) * 1.5;
    vec3 specular = spec * sunColor;

    vec3 color = mix(waterColor, reflection, F);
    color += diffuse + specular;
    color = mix(color, vec3(1.0), foam * 0.5);

    FragColor = vec4(color, 1.0);
}
