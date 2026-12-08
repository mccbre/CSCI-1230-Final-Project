#version 330 core

in vec2 uv;
in vec4 particleColor;
in float viewDepth;


uniform sampler2D sceneDepth;
uniform vec4 viewportRect; // x, y, width, height in pixels

// fog
uniform bool fogEnabled;
uniform int fogMode;
uniform float fogStart;
uniform float fogEnd;
uniform float fogDensity;

//fog math https://opengl-notes.readthedocs.io/en/latest/topics/texturing/aliasing.html#fog
float fogFactor(float d) {
    float f;
    if (fogMode == 0) f = (fogEnd - d) / (fogEnd - fogStart);
    else if (fogMode == 1) f = exp(-fogDensity * d);
    else f = exp(-(fogDensity * d) * (fogDensity * d));
    return clamp(f, 0.0, 1.0);
}

out vec4 fragColor;

void main() {
    // hidden behind something in the scene
    vec2 screenUV = (gl_FragCoord.xy - viewportRect.xy) / viewportRect.zw;
    // if (gl_FragCoord.z > texture(sceneDepth, screenUV).r) discard;

    // glow is brighter in the middle
    float glow = max(0.0, 1.0 - length(uv));
    glow = glow * glow;

    // additive blending
    float f = fogEnabled ? fogFactor(viewDepth) : 1.0;
    // fragColor = vec4(particleColor.rgb, particleColor.a * glow * f);
    // HDR emission
    float emissionStrength = 6.0;
    vec3 emission = particleColor.rgb * emissionStrength;

    fragColor = vec4(
        emission,
        particleColor.a * glow * f
    );
    // fragColor = vec4(1.0, 0.0, 0.0, 1.0);
}
