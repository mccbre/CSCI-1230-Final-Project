#version 330 core

layout(location = 0) in vec2 corner; //particles corner, -0.5 to 0.5
layout(location = 1) in vec4 posSize; // xyz = particle center, w = size
layout(location = 2) in vec4 color;

uniform mat4 view;
uniform mat4 proj;

out vec2 uv;
out vec4 particleColor;
out float viewDepth; // distance in front of the camera, for fog

void main() {
    // rows of the view matrix are the camera's u (right) and v (up) vectors
    vec3 camRight = vec3(view[0][0], view[1][0], view[2][0]);
    vec3 camUp = vec3(view[0][1], view[1][1], view[2][1]);

    // build the quad facing the camera
    vec3 worldPos = posSize.xyz + (camRight * corner.x + camUp * corner.y) * posSize.w;

    uv = corner * 2.0; // -1 to 1
    particleColor = color;
    vec4 viewPos = view * vec4(worldPos, 1.0);
    viewDepth = -viewPos.z;
    gl_Position = proj * viewPos;
    // vec4 viewPos = view * vec4(posSize.xyz, 1.0);

    // // Keep a fixed particle size
    // viewPos.xy += corner * posSize.w;

    // uv = corner * 2.0;
    // particleColor = color;
    // viewDepth = -viewPos.z;

    // gl_Position = proj * viewPos;
}
