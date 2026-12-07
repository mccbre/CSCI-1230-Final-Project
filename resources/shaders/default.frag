#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;

out vec4 fragColor;

// Must match the order of LightType in scenedata.h
const int LIGHT_POINT       = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_SPOT        = 2;
const int MAX_LIGHTS        = 8;

struct Light {
    int  type;
    vec3 color;
    vec3 position;     // world space (point, spot)
    vec3 direction;    // world space (directional, spot)
    vec3 attenuation;  // c1, c2, c3
    float angle;       // spot: outer cone half-angle, radians
    float penumbra;    // spot: width of the falloff band, radians
};

uniform Light lights[MAX_LIGHTS];
uniform int numLights;

// Global coefficients
uniform float ka;
uniform float kd;
uniform float ks;

// Material
uniform vec3 cAmbient;
uniform vec3 cDiffuse;
uniform vec3 cSpecular;
uniform float shininess;

uniform vec3 cameraPosition;

// BRYCE SCROLLS
// Same idea as McCormick's water: texture coordinates come from the world
// position and slide over time (no mesh UVs needed).
uniform float time;              // seconds since start (same name McCormick uses)
uniform bool useTexture;
uniform sampler2D colorTexture;  // texture unit 5
uniform vec2 textureScale;       // tiles per world unit (textureU, textureV)
uniform vec2 scrollSpeed;        // texture lengths per second (textureScroll)
uniform float textureBlend;      // 0 = material color, 1 = texture (blend)

// project the world position onto the plane the surface faces, then scroll
vec2 worldUV(vec3 N) {
    vec3 a = abs(N);
    vec2 p;
    if (a.y >= a.x && a.y >= a.z) p = worldPosition.xz;   // floors / tops
    else if (a.x >= a.z) p = worldPosition.zy;            // walls facing x
    else p = worldPosition.xy;                            // walls facing z
    return p * textureScale + time * scrollSpeed;
}
//end BRYCE

float attenuation(Light light, float dist) {
    vec3 c = light.attenuation;
    return min(1.0, 1.0 / (c.x + c.y * dist + c.z * dist * dist));
}

// Angular falloff for spot lights: full intensity inside (angle - penumbra),
// zero outside angle, smooth cubic in between.
float spotFalloff(Light light, vec3 toFragment) {
    float x = acos(clamp(dot(normalize(light.direction), toFragment), -1.0, 1.0));
    float outer = light.angle;
    float inner = light.angle - light.penumbra;
    if (x <= inner) return 1.0;
    if (x >= outer) return 0.0;
    float t = (x - inner) / (outer - inner);
    return 1.0 - (-2.0 * t * t * t + 3.0 * t * t);
}

// ---------- Shadow Mapping + Realtime Soft Shadows ----------
uniform mat4 lightSpaceMatrix;
uniform sampler2D shadowMap;
uniform bool shadowsEnabled;
uniform int shadowLightIndex;
uniform float shadowBias;
uniform int softShadowMode;   // 0 hard, 1 PCF, 2 PCSS
uniform int pcfRadius;
uniform float lightSize;

// Fraction of the (2r+1)^2 samples, spaced stepUV apart, that are lit
float pcf(vec2 uv, float depth, vec2 stepUV, int r) {
    float lit = 0.0;
    for (int x = -r; x <= r; x++)
        for (int y = -r; y <= r; y++)
            lit += depth > texture(shadowMap, uv + vec2(x, y) * stepUV).r ? 0.0 : 1.0;
    float n = float(2 * r + 1);
    return lit / (n * n);
}

// 1 = fully lit, 0 = fully in shadow
float shadowVisibility(vec3 N, vec3 L) {
    vec4 lightSpacePos = lightSpaceMatrix * vec4(worldPosition, 1.0);
    vec3 p = lightSpacePos.xyz / lightSpacePos.w * 0.5 + 0.5;    // light NDC -> [0,1]
    if (p.z > 1.0 || any(lessThan(p.xy, vec2(0.0))) || any(greaterThan(p.xy, vec2(1.0))))
        return 1.0;                                              // outside the light frustum
    float NdotL = max(dot(N, L), 0.0);
    float bias = max(shadowBias * (1.0 - NdotL), 0.1 * shadowBias);   // slope-scaled bias
    float depth = p.z - bias;
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));

    if (softShadowMode == 0) return pcf(p.xy, depth, texel, 0);          // hard
    if (softShadowMode == 1) return pcf(p.xy, depth, texel, pcfRadius);  // fixed-width PCF

    // PCSS step 1: average depth of the blockers around this point
    float blockerSum = 0.0;
    int blockers = 0;
    for (int x = -2; x <= 2; x++)
        for (int y = -2; y <= 2; y++) {
            float d = texture(shadowMap, p.xy + vec2(x, y) * (lightSize / 2.0)).r;
            if (d < depth) { blockerSum += d; blockers++; }
        }
    if (blockers == 0) return 1.0;
    float blocker = blockerSum / float(blockers);
    // Step 2: penumbra widens with the receiver-blocker gap (sharp at contact)
    float penumbraUV = lightSize * (depth - blocker) / max(blocker, 1e-4);
    // Step 3: 7x7 PCF over that width
    return pcf(p.xy, depth, max(vec2(penumbraUV / 3.0), texel), 3);
}

void main() {
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(cameraPosition - worldPosition);

    vec3 color = ka * cAmbient;

    // BRYCE SCROLL
    vec3 diffuseColor = cDiffuse;
    if (useTexture) {
        vec3 texColor = texture(colorTexture, worldUV(N)).rgb;
        diffuseColor = mix(cDiffuse, texColor, textureBlend);
    }
    // END SCROLL

    for (int i = 0; i < numLights; i++) {
        Light light = lights[i];

        vec3 L;              // surface -> light
        float intensity = 1.0;

        if (light.type == LIGHT_DIRECTIONAL) {
            L = normalize(-light.direction);
        } else {
            vec3 toLight = light.position - worldPosition;
            float dist = length(toLight);
            L = toLight / dist;
            intensity = attenuation(light, dist);
            if (light.type == LIGHT_SPOT) {
                intensity *= spotFalloff(light, -L);
            }
        }

        float NdotL = dot(N, L);
        if (NdotL <= 0.0 || intensity <= 0.0) continue;

        vec3 diffuse = kd * diffuseColor * NdotL;   // BRYCE SCROLL

        // Reflect L about N by hand
        vec3 R = 2.0 * NdotL * N - L;
        float RdotV = max(dot(R, V), 0.0);
        // pow(0, y) is undefined for y <= 0, so only evaluate when RdotV > 0
        vec3 specular = (RdotV > 0.0) ? ks * cSpecular * pow(RdotV, shininess) : vec3(0.0);

        // Shadow Mapping: only the shadow-casting light is occluded; ambient is untouched
        float vis = (shadowsEnabled && i == shadowLightIndex) ? shadowVisibility(N, L) : 1.0;
        color += vis * intensity * light.color * (diffuse + specular);
    }

    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}