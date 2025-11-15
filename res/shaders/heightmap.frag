#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in float Height;
in float Slope;

uniform sampler2D texGrass;
uniform sampler2D texRock;
uniform sampler2D texSnow;

void main() {
    // базовые текстуры
    vec3 grassColor = texture(texGrass, TexCoord * 6.0).rgb;
    vec3 rockColor  = texture(texRock,  TexCoord * 6.0).rgb;
    vec3 snowColor  = texture(texSnow,  TexCoord * 6.0).rgb;

    // высотные переходы
    float hRock = smoothstep(10.0, 25.0, Height);
    float hSnow = smoothstep(25.0, 40.0, Height);

    // наклон (склон → камни)
    float sRock = smoothstep(0.3, 0.8, Slope);

    // смешиваем всё
    vec3 base = mix(grassColor, rockColor, max(hRock, sRock));
    vec3 final = mix(base, snowColor, hSnow);

    FragColor = vec4(final, 1.0);
}
