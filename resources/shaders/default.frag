#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;
in vec3 worldTangent;
in float tangentW;

out vec4 fragColor;

// Must match the order of LightType in scenedata.h
const int LIGHT_POINT       = 0;
const int LIGHT_DIRECTIONAL = 1;
const int LIGHT_SPOT        = 2;
const int MAX_LIGHTS        = 8;

const float TILE_SIZE = 12.0;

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

// Material (per instance)
flat in vec3 matAmbient;
flat in vec3 matDiffuse;
flat in vec3 matSpecular;
flat in float matShininess;
flat in vec3 matEmissive;


uniform vec3 cameraPosition;

// ---------- Normal Mapping (McCormick) ----------
uniform bool normalMapping;     // N key
uniform bool sphereMapping;     // geodesic sphere details
uniform sampler2D normalMap;
// Water ripple
uniform float time;
uniform bool isWater;
uniform sampler2D waterNormalMap;
uniform sampler2D groundNormalMap;
// ---------- Reflection -----
uniform bool renderingReflection;
uniform float waterHeight;
uniform sampler2D reflectionTexture;
uniform mat4 reflectionViewProj;
uniform float gradingTime;

// ---------- Shadow Mapping + Realtime Soft Shadows (Khadija) ----------
uniform mat4 lightSpaceMatrix;
uniform sampler2D shadowMap;
uniform bool shadowsEnabled;
uniform int shadowLightIndex;
uniform float shadowBias;
uniform int softShadowMode;   // 0 hard, 1 PCF, 2 PCSS
uniform int pcfRadius;
uniform float lightSize;

// BRYCE SCROLLS
// Same idea as McCormick's water: texture coordinates come from the world
// position and slide over time (no mesh UVs needed).
// (uses McCormick's `time` uniform declared above)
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

float hash21(vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash21(i), hash21(i + vec2(1.0, 0.0)), u.x),
               mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x), u.y);
}

// Fraction of the (2r+1)^2 samples, spaced stepUV apart, that are lit
float pcf(vec2 uvShadow, float depth, vec2 stepUV, int r) {
    float lit = 0.0;
    for (int x = -r; x <= r; x++)
        for (int y = -r; y <= r; y++)
            lit += depth > texture(shadowMap, uvShadow + vec2(x, y) * stepUV).r ? 0.0 : 1.0;
    float n = float(2 * r + 1);
    return lit / (n * n);
}

// 1 = fully lit, 0 = fully in shadow.
// Uses the GEOMETRIC normal for the bias: normal-mapped normals would cause acne.
float shadowVisibility(vec3 Ngeo, vec3 L) {
    vec4 lightSpacePos = lightSpaceMatrix * vec4(worldPosition, 1.0);
    vec3 p = lightSpacePos.xyz / lightSpacePos.w * 0.5 + 0.5;    // light NDC -> [0,1]
    if (p.z > 1.0 || any(lessThan(p.xy, vec2(0.0))) || any(greaterThan(p.xy, vec2(1.0))))
        return 1.0;                                              // outside the light frustum
    float NdotL = max(dot(Ngeo, L), 0.0);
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
float computeLEDMask(vec2 uv) {
    vec2 A = vec2(0.0, 0.0);
    vec2 B = vec2(1.0, 0.0);
    vec2 C = vec2(0.5, 0.8660254);

    float dA = distance(uv, A);
    float dB = distance(uv, B);
    float dC = distance(uv, C);

    float d = min(dA, min(dB, dC));

    return 1.0 - smoothstep(0.02, 0.08, d);
}
vec3 getEpcotColor(float height, float animationTime) {
    height = clamp(height, 0.0, 1.0);

    float t = 0.5 + 0.5 *
        sin(height * 3.14159 - animationTime * 0.5);

    vec3 bottomColor = vec3(1.5, 0.65, 0.02);
    vec3 middleColor = vec3(0.45, 0.03, 1.2);
    vec3 topColor = vec3(0.15, 0.35, 1.2);

    if (t < 0.5) {
        return mix(bottomColor, middleColor, t * 2.0);
    }

    return mix(middleColor, topColor, (t - 0.5) * 2.0);
}
void main() {
    float nightFactor = smoothstep(0.3, 0.85, gradingTime);
    // Remove geometry below the reflection plane
    if (renderingReflection &&
        worldPosition.y < waterHeight) {
        discard;
    }

    vec3 Ngeo = normalize(worldNormal);   // geometric normal (shadow bias)
    vec3 N = Ngeo;
    float seam = 1.0;

    if (sphereMapping && tangentW != 0.0) {
        vec3 T = normalize(worldTangent - N * dot(N, worldTangent));
        vec3 B = cross(N, T) * tangentW;
        vec4 texel = texture(normalMap, uv);
        vec3 tangentNormal = texel.rgb * 2.0 - 1.0;
        N = normalize(mat3(T, B, N) * tangentNormal);
        seam = texel.a;
    }

    // Ground check
    bool isGround = !isWater && worldNormal.y > 0.9 && abs(worldPosition.y) < 0.05;
    // Bumps fade in distance
    float bumpFade = clamp(1.0 - 2.0 * fwidth(worldPosition.x / 0.12), 0.0, 1.0);
    float groutFade = clamp(1.0 - 40.0 * fwidth(worldPosition.x / TILE_SIZE), 0.0, 1.0);

    // Concrete seam normal mapping
    if (isGround && normalMapping) {
        vec3 t = texture(groundNormalMap, worldPosition.xz / TILE_SIZE).rgb * 2.0 - 1.0;
        N = normalize(vec3(t.x, t.z, t.y));
    }

    vec3 V = normalize(cameraPosition - worldPosition);
    float ambientStrength = mix(1.8, 1.0, nightFactor);
    vec3 color = ka * matAmbient * ambientStrength;

    // Normal mapping on top of lagoon
    bool isWaterSurface = isWater && worldNormal.y > 0.9;
    if (isWaterSurface && normalMapping) {
        // 2 layers
        vec2 uv1 = worldPosition.xz * 0.35 + time * vec2(0.03, 0.012);
        vec2 uv2 = worldPosition.xz * 0.22 + time * vec2(-0.02, 0.028);
        vec3 n1 = texture(waterNormalMap, uv1).rgb * 2.0 - 1.0;
        vec3 n2 = texture(waterNormalMap, uv2).rgb * 2.0 - 1.0;
        // Combine layers
        vec3 n = normalize(n1 + n2 * 0.6);
        // Control ripple strength
        float waveStrength = 0.35;
        n = normalize(vec3(n.xy * waveStrength, n.z));

        N = normalize(vec3(n.x, n.z, n.y));
    }

    // BRYCE SCROLL
    vec3 diffuseColor = matDiffuse;   // per-instance material (McCormick)
    if (useTexture) {
        vec3 texColor = texture(colorTexture, worldUV(N)).rgb;
        diffuseColor = mix(matDiffuse, texColor, textureBlend);
    }
    // END SCROLL

    for (int i = 0; i < numLights; i++) {
        Light light = lights[i];
        if (light.type == LIGHT_DIRECTIONAL) {
            vec3 dayLight = vec3(1.0, 0.96, 0.88);
            vec3 nightLight = light.color;

            light.color = mix(dayLight * 0.8,
                              nightLight,
                              nightFactor);
        }
        // Epcot environmental lights
        if (light.type == LIGHT_POINT && (i == 3 || i == 4)) {
            float height = clamp(
                (light.position.y - 4.0) / 38.0,
                0.0, 1.0
            );

            float phase = (i == 3) ? 0.0 : 1.5;

            light.color = getEpcotColor(height, time + phase) * 1.5 * nightFactor;;
        }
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
        vec3 Nd = isWaterSurface ? Ngeo : N;
        float NdotL = dot(Nd, L);
        if (NdotL <= 0.0 || intensity <= 0.0) continue;

        vec3 diffuse = kd * diffuseColor * NdotL;   // BRYCE SCROLL

        // Reflect L about N by hand
        vec3 R = 2.0 * dot(N, L) * N - L;
        float RdotV = max(dot(R, V), 0.0);
        // pow(0, y) is undefined for y <= 0, so only evaluate when RdotV > 0
        vec3 specular = (RdotV > 0.0) ? ks * matSpecular * pow(RdotV, matShininess) : vec3(0.0);
        // Shadow Mapping: only the shadow-casting light is occluded; ambient is untouched
        float vis = (shadowsEnabled && i == shadowLightIndex) ? shadowVisibility(Ngeo, L) : 1.0;
        color += vis * intensity * light.color * (diffuse + specular);
    }
    color *= mix(0.25, 1.0, seam);

    // Ground pavement
    if (isGround) {
        vec2 p = worldPosition.xz;
        // Color variation (2 noise layers)
        float mottle = 0.94 + 0.08 * valueNoise(p * 1.8) + 0.04 * valueNoise(p * 5.0);
        // Pebbles
        vec2 cellCoord = p / 0.12;
        vec2 cell = floor(cellCoord);
        vec2 center = vec2(hash21(cell), hash21(cell + 17.0)) * 0.6 + 0.2;
        float radius = 0.15 + 0.25 * hash21(cell + 31.0);
        float inPebble = 1.0 - smoothstep(0.8 * radius, radius, length(fract(cellCoord) - center));
        float hasPebble = step(0.4, hash21(cell + 71.0));
        // Different colored pebbles
        float pebbleShade = mix(0.75, 1.3, hash21(cell + 53.0));
        float speckle = mix(1.0, pebbleShade, inPebble * hasPebble);
        float detail = bumpFade;
        speckle = mix(1.0, speckle, detail);
        // Grout lines
        vec2 j = fract(p / TILE_SIZE);
        float joint = 1.0 - step(0.003, j.x) * step(0.003, j.y);
        joint *= groutFade;
        color *= mottle * speckle * mix(1.0, 0.85, joint);
    }
    vec3 emission = matEmissive;

    if (sphereMapping) {
        float height = clamp(
            (worldPosition.y - 4.0) / 38.0,
            0.0, 1.0
        );

        emission *= getEpcotColor(height, time);

        float ledMask = computeLEDMask(uv);

        vec3 surfaceEmission = emission * 0.45;
        vec3 ledEmission = emission * ledMask * 8.0;

        color += (surfaceEmission + ledEmission) * nightFactor;
    } else {
        color += emission;
    }
    if (isWaterSurface && !renderingReflection) {

        vec4 reflectionClip =
            reflectionViewProj * vec4(worldPosition, 1.0);

        vec2 reflectionUV = reflectionClip.xy / reflectionClip.w;

        reflectionUV = reflectionUV * 0.5 + 0.5;

        // Distort reflection using animated water normals
        float distortionStrength = 0.035;

        vec2 distortion = vec2( N.x * 0.065, N.z * 0.015);

        reflectionUV += distortion;

        // Prevent sampling outside the texture
        reflectionUV = clamp(reflectionUV, 0.001, 0.999);

        vec3 reflectionColor =
            texture(reflectionTexture, reflectionUV).rgb;

        // Reduce reflected HDR intensity
        reflectionColor *= 0.75;

        float NdotV = clamp(dot(N, V), 0.0, 1.0);
        float fresnel = 0.02 + 0.98 * pow(1.0 - NdotV, 5.0);
        float reflectionWeight = mix(0.5, 0.9, fresnel);
        vec3 waterTint = vec3(0.015, 0.025, 0.06);

        color = mix(color + waterTint, reflectionColor, reflectionWeight);
    }

    fragColor = vec4(max(color, vec3(0.0)), 1.0);
}