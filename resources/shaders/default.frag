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

// Material
flat in vec3 matAmbient;
flat in vec3 matDiffuse;
flat in vec3 matSpecular;
flat in float matShininess;

uniform vec3 cameraPosition;

// Normal Mapping
// Used for N key
uniform bool normalMapping;
// Geodesic Sphere details
uniform bool sphereMapping;
uniform sampler2D normalMap;
// Water ripple
uniform float time;
uniform bool isWater;
uniform sampler2D waterNormalMap;
uniform sampler2D groundNormalMap;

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

float hash21 (vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract (p);
    vec2 u = f * f * (3.0 - 2.0 * f) ;
    return mix(mix(hash21(i), hash21(i + vec2 (1.0, 0.0)), u.x),
    mix(hash21(i + vec2(0.0, 1.0)), hash21(i + vec2(1.0, 1.0)), u.x), u.y);
}

void main() {
    vec3 N = normalize(worldNormal);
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
    bool isGround = !isWater && worldNormal.y > 0.9 && abs (worldPosition.y) < 0.05;
    // Bumps fade in distance
    float bumpFade = clamp(1.0 - 2.0 * fwidth(worldPosition.x / 0.12), 0.0, 1.0);
    float groutFade = clamp(1.0 - 40.0 * fwidth(worldPosition.x / TILE_SIZE), 0.0, 1.0);

    // Concrete seam normal mapping
    if (isGround && normalMapping) {
        vec3 t = texture(groundNormalMap, worldPosition.xz / TILE_SIZE).rgb * 2.0 - 1.0;
        N = normalize(vec3(t.x, t.z, t.y));
    }

    vec3 V = normalize(cameraPosition - worldPosition);

    vec3 color = ka * matAmbient;

    // Normal mapping on top of lagoon
    bool isWaterSurface = isWater && worldNormal.y > 0.9;
    if (isWaterSurface && normalMapping) {
        // 2 layers
        vec2 uv1 = worldPosition.xz * 0.15 + time * vec2(0.03, 0.012);
        vec2 uv2 = worldPosition.xz * 0.22 + time * vec2(0.02, 0.028);
        vec3 n1 = texture(waterNormalMap, uv1).rgb * 2.0 - 1.0;
        vec3 n2 = texture(waterNormalMap, uv2).rgb * 2.0 - 1.0;
        // Combine layers
        vec3 n = normalize(n1 + n2);
        N = normalize(vec3(n.x, n.z, n.y));
    }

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
        vec3 Nd = isWaterSurface ? normalize(worldNormal) : N;
        float NdotL = dot(Nd, L);
        if (NdotL <= 0.0 || intensity <= 0.0) continue;

        vec3 diffuse = kd * matDiffuse * NdotL;

        // Reflect L about N by hand
        vec3 R = 2.0 * dot(N, L) * N - L;
        float RdotV = max(dot(R, V), 0.0);
        // pow(0, y) is undefined for y <= 0, so only evaluate when RdotV > 0
        // vec3 specular = (RdotV > 0.0) ? ks * cSpecular * pow(RdotV, shininess) : vec3(0.0);
        vec3 specular = (RdotV > 0.0) ? ks * matSpecular * pow(RdotV, matShininess) : vec3(0.0);

        color += intensity * light.color * (diffuse + specular);
    }

    color *= mix(0.25, 1.0, seam);

    // Ground pavement
    if (isGround) {
        vec2 p = worldPosition.xz;
        // Color variation (2 noise layers)
        float mottle = 0.94 + 0.08 * valueNoise(p * 1.8) + 0.04 * valueNoise(p * 5.0);
        // Pebbles
        vec2 cellCoord = p / 0.12;
        vec2 cell = floor (cellCoord);
        vec2 center = vec2(hash21(cell), hash21(cell + 17.0)) * 0.6 + 0.2;
        float radius = 0.15 + 0.25 * hash21(cell + 31.0);
        float inPebble = 1.0 - smoothstep(0.8 * radius, radius, length(fract(cellCoord) - center));
        float hasPebble = step(0.4, hash21(cell + 71.0));
        // Different colored pebbles
        float pebbleShade = mix(0.75, 1.3, hash21(cell + 53.0));
        float speckle = mix (1.0, pebbleShade, inPebble * hasPebble);
        float detail = bumpFade;
        speckle = mix(1.0, speckle, detail);
        // Grout lines
        vec2 j = fract(p / TILE_SIZE);
        float joint = 1.0 - step(0.003, j.x) * step(0.003, j.y);
        joint *= groutFade;
        color *= mottle * speckle * mix (1.0, 0.85, joint);
    }

    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
