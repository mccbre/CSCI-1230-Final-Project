#version 330 core

layout(location = 0) in vec3 objectPosition;
layout(location = 1) in vec3 objectNormal;

out vec3 worldPosition;
out vec3 worldNormal;

uniform mat4 modelMatrix;
uniform mat3 normalMatrix;   // inverse-transpose of modelMatrix's upper 3x3, computed on the CPU
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

void main() {
    vec4 world = modelMatrix * vec4(objectPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal = normalMatrix * objectNormal;
    gl_Position = projMatrix * viewMatrix * world;
}
