#version 330 core

layout(location = 0) in vec3 objectPosition;
layout(location = 1) in vec3 objectNormal;
layout(location = 2) in vec2 objectUV;
layout(location = 3) in vec4 objectTangent;

layout(location = 4) in mat4 instanceModel;
layout(location = 8) in mat3 instanceNormal;
layout(location = 11) in vec3 instanceAmbient;
layout(location = 12) in vec3 instanceDiffuse;
layout(location = 13) in vec3 instanceSpecular;
layout(location = 14) in float instanceShininess;

uniform bool useInstancing;

out vec3 worldPosition;
out vec3 worldNormal;
out vec2 uv;
out vec3 worldTangent;
out float tangentW;

flat out vec3 matAmbient;
flat out vec3 matDiffuse;
flat out vec3 matSpecular;
flat out float matShininess;

uniform mat4 modelMatrix;
uniform vec3 cAmbient;
uniform vec3 cDiffuse;
uniform vec3 cSpecular;
uniform float shininess;
// inverse-transpose of modelMatrix's upper 3x3, computed on the CPU
uniform mat3 normalMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

void main() {
    mat4 model = useInstancing ? instanceModel : modelMatrix;
    mat3 nMatrix = useInstancing ? instanceNormal : normalMatrix;
    vec4 world = model * vec4(objectPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal = nMatrix * objectNormal;
    worldTangent = mat3(model) * objectTangent.xyz;
    tangentW = objectTangent.w;
    uv = objectUV;
    matAmbient = useInstancing ? instanceAmbient : cAmbient;
    matDiffuse = useInstancing ? instanceDiffuse : cDiffuse;
    matSpecular = useInstancing ? instanceSpecular : cSpecular;
    matShininess = useInstancing ? instanceShininess : shininess;
    gl_Position = projMatrix * viewMatrix * world;
}
