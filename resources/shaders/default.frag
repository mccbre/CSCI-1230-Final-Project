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

void main() {
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(cameraPosition - worldPosition);

    vec3 color = ka * cAmbient;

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

        vec3 diffuse = kd * cDiffuse * NdotL;

        // Reflect L about N by hand
        vec3 R = 2.0 * NdotL * N - L;
        float RdotV = max(dot(R, V), 0.0);
        // pow(0, y) is undefined for y <= 0, so only evaluate when RdotV > 0
        vec3 specular = (RdotV > 0.0) ? ks * cSpecular * pow(RdotV, shininess) : vec3(0.0);

        color += intensity * light.color * (diffuse + specular);
    }

    fragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
