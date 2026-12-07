#version 330 core

// Shadow Mapping: depth-only pass rendered from the shadow light's point of view.
// Uses the same vertex layout as default.vert so instanced and non-instanced
// geometry (McCormick's instancing, trees, lagoon) all cast shadows.
layout(location = 0) in vec3 objectPosition;
layout(location = 4) in mat4 instanceModel;

uniform bool useInstancing;
uniform mat4 modelMatrix;
uniform mat4 lightSpaceMatrix;   // light projection * light view

void main() {
    mat4 model = useInstancing ? instanceModel : modelMatrix;
    gl_Position = lightSpaceMatrix * model * vec4(objectPosition, 1.0);
}