#version 330 core

// Shadow Mapping: depth-only pass rendered from the shadow light's point of view
layout(location = 0) in vec3 position;

uniform mat4 modelMatrix;
uniform mat4 lightSpaceMatrix;   // light projection * light view

void main() {
    gl_Position = lightSpaceMatrix * modelMatrix * vec4(position, 1.0);
}