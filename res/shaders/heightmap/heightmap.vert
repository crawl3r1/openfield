#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBitangent;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
out float Height;
out float Slope;
out mat3 TBN;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform vec4 plane;

void main() {
    // ==== World position ====
    vec4 worldPos = model * vec4(aPos, 1.0);
    FragPos = worldPos.xyz;

    // clipping plane
    gl_ClipDistance[0] = dot(worldPos, plane);

    // ==== World normal ====
    mat3 normalMatrix = mat3(transpose(inverse(model)));
    Normal = normalize(normalMatrix * aNormal);

    // ==== TBN in world-space ====
    vec3 T = normalize(normalMatrix * aTangent);
    vec3 B = normalize(normalMatrix * aBitangent);
    vec3 N = Normal;
    TBN = mat3(T, B, N);

    // ==== UV ====
    TexCoord = aTexCoord;

    // ==== FIX: no more camera-dependent shading ====
    Height = worldPos.y;
    Slope  = 1.0 - abs(Normal.y);

    gl_Position = projection * view * worldPos;
}
