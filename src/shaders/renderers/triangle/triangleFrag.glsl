#version 430 core

uniform vec3 backgroundColor;

out vec4 FragColor;

in vec3 vClipPos;
in vec3 normal;

uniform vec3 lightDir;
uniform vec4 modelColor;

void main() {
    float lighting = dot(normal, normalize(lightDir));
    lighting = lighting * 0.5 + 0.5;
    vec3 color = mix(backgroundColor * 0.7, modelColor.rgb, lighting);

    FragColor = vec4(color, modelColor.a);
}