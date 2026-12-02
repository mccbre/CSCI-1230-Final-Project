#version 330 core
in vec2 uv;

uniform sampler2D colorTex;

uniform sampler2D bloomLevel0;
uniform sampler2D bloomLevel1;
uniform sampler2D bloomLevel2;

uniform float bloomIntensity;

out vec4 fragColor;

void main(){
    vec4 original = texture(colorTex, uv);
    vec3 bloom0 = texture(bloomLevel0, uv).rgb;
    vec3 bloom1 = texture(bloomLevel1, uv).rgb;
    vec3 bloom2 = texture(bloomLevel2, uv).rgb;
    vec3 bloom = bloom0 * 0.6 + bloom1 * 0.3 + bloom2 * 0.1;
    vec3 result = original.rgb + bloom * bloomIntensity;
    fragColor = vec4(result, original.a);
}