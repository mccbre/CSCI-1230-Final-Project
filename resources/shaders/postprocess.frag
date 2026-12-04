#version 330 core
in vec2 uv;
uniform sampler2D colorTex;
uniform sampler2D depthTex;
uniform bool showDepth;
uniform float nearPlane;
uniform float farPlane;
uniform sampler2D shadowTex;   // unit 2: light's depth map
uniform bool showShadowMap;
out vec4 fragColor;

float linearizeDepth(float d) {
    float zNdc = d * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - zNdc * (farPlane - nearPlane));
}

void main() {
    if (showShadowMap) {
        fragColor = vec4(vec3(texture(shadowTex, uv).r), 1.0);
        return;
    }
    if (showDepth) {
        float dist = linearizeDepth(texture(depthTex, uv).r);
        float t = clamp((dist - nearPlane) / (farPlane - nearPlane), 0.0, 1.0);
        fragColor = vec4(vec3(t), 1.0);   // black = near, white = far
        return;
    }
    fragColor = texture(colorTex, uv);
}