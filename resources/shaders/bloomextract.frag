#version 330 core
in vec2 uv;

uniform sampler2D colorTex;
uniform float threshold;
uniform float softKnee;

out vec4 fragColor;

void main(){
    vec3 color = max(texture(colorTex, uv).rgb, vec3(0.0));
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    // soft threshold
    float contribution = smoothstep(threshold - softKnee, threshold + softKnee, luminance);
    fragColor = vec4(color * contribution, 1.0);
}
