#version 330 core

out vec4 fragColor;

uniform mat4 inverseViewProj;
uniform vec3 cameraPosition;
uniform vec2 resolution;
uniform float gradingTime;

void main() {
    vec2 uv = gl_FragCoord.xy / resolution;
    vec2 ndc = uv * 2.0 - 1.0;

    vec4 world = inverseViewProj * vec4(ndc, 1.0, 1.0);
    world /= world.w;

    vec3 dir = normalize(world.xyz - cameraPosition);

    float height = clamp(dir.y, 0.0, 1.0);

    // Day
    vec3 dayHorizon = vec3(0.72, 0.85, 1.0);
    vec3 dayZenith = vec3(0.12, 0.35, 0.75);

    // Sunset
    vec3 sunsetHorizon = vec3(0.9, 0.35, 0.12);
    vec3 sunsetZenith = vec3(0.08, 0.10, 0.30);

    // Night
    vec3 nightHorizon = vec3(0.08, 0.12, 0.24);
    vec3 nightZenith = vec3(0.015, 0.025, 0.08);

    vec3 horizonColor;
    vec3 zenithColor;

    if (gradingTime < 0.5) {
        float phase = gradingTime * 2.0;

        horizonColor = mix(dayHorizon, sunsetHorizon, phase);
        zenithColor = mix(dayZenith, sunsetZenith, phase);
    } else {
        float phase = (gradingTime - 0.5) * 2.0;

        horizonColor = mix(sunsetHorizon, nightHorizon, phase);
        zenithColor = mix(sunsetZenith, nightZenith, phase);
    }

    float t = smoothstep(0.0, 0.5, height);

    vec3 skyColor = mix(horizonColor, zenithColor, t);

    fragColor = vec4(skyColor, 1.0);
}