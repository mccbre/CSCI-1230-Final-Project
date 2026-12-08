#version 330 core

in vec2 uv;

uniform sampler2D colorTex;   // unit 0: scene color (or the latest post-process output)
uniform sampler2D depthTex;   // unit 1: scene depth (Depth Buffers)
uniform sampler2D shadowTex;  // unit 2: light's depth map (Shadow Mapping debug view)

uniform bool showDepth;
uniform bool showShadowMap;
uniform bool enablePostProcess;
uniform float nearPlane;
uniform float farPlane;

out vec4 fragColor;

// Depth texture stores non-linear window depth in [0, 1].
// Convert back to view-space distance (in [near, far]).
float linearizeDepth(float d) {
    float zNdc = d * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - zNdc * (farPlane - nearPlane));
}

void main() {
    // Debug views first (Khadija)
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

    // Post-processing pipeline test effect (Ya-Chi)
    if (enablePostProcess) {
        fragColor.rgb = 1.0 - fragColor.rgb;
    }
}