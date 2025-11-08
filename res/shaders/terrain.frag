#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform sampler2D diffuseMap;

void main(){
    vec3 lightDir = normalize(vec3(-0.2, -1.0, -0.3));
    vec3 lightColor = vec3(1.0);
    vec3 diffuse = max(dot(Normal, -lightDir), 0.0) * lightColor * texture(diffuseMap, TexCoords).rgb;
    vec3 ambient = 0.2 * texture(diffuseMap, TexCoords).rgb;
    FragColor = vec4(diffuse + ambient, 1.0);
}