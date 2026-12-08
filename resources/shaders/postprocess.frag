#version 330 core

in vec2 uv;

uniform sampler2D colorTex;   // unit 0: scene color (or the latest post-process output)
uniform sampler2D depthTex;   // unit 1: scene depth (Depth Buffers)
uniform sampler2D shadowTex;  // unit 2: light's depth map (Shadow Mapping debug view)

uniform bool showDepth;
uniform bool showShadowMap;
uniform float nearPlane;
uniform float farPlane;

out vec4 fragColor;

// Bryce FOG
// Uses the depth buffer: depth -> distance -> how much fog
uniform bool fogEnabled;
uniform vec3 fogColor;
uniform int fogMode;        // 0 linear, 1 exponential, 2 exponential squared
uniform float fogStart;     // linear: fog begins here
uniform float fogEnd;       // linear: fully fogged here
uniform float fogDensity;   // exponential modes
// end of addition

// Depth texture stores non-linear window depth in [0, 1].
// Convert back to view-space distance (in [near, far]).
float linearizeDepth(float d) {
    float zNdc = d * 2.0 - 1.0;
    return (2.0 * nearPlane * farPlane) /
           (farPlane + nearPlane - zNdc * (farPlane - nearPlane));
}


// Bryce FOG
// how much of the scene color is left at distance d (1 = no fog, 0 = all fog)
float fogFactor(float d) {
    float f;
    if (fogMode == 0) {
        f = (fogEnd - d) / (fogEnd - fogStart);
    } else if (fogMode == 1) {
        f = exp(-fogDensity * d);
    } else {
        float x = fogDensity * d;
        f = exp(-x * x);
    }
    return clamp(f, 0.0, 1.0);
}
// end of new stuff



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

    // Bryce FOG
    if (fogEnabled) {
        float depth = texture(depthTex, uv).r;
        // empty background (depth 1) is all fog, so the sky matches the fog color
        float f = depth >= 1.0 ? 1.0 : fogFactor(linearizeDepth(depth));
        fragColor.rgb = f * fragColor.rgb + (1.0 - f) * fogColor;
    }
    // end of addition
}