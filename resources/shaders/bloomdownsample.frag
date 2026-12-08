#version 330 core
in vec2 uv;
uniform sampler2D colorTex;
out vec4 fragColor;

void main(){
    vec2 texelSize = 1.0 / vec2(textureSize(colorTex, 0));
    vec2 offset = texelSize * 0.5; // uv at middle of 4 pixels

    vec3 result = vec3(0.0);
    // Box filter
    result += texture(colorTex, uv + vec2(-offset.x, -offset.y)).rgb;
    result += texture(colorTex, uv + vec2( offset.x, -offset.y)).rgb;
    result += texture(colorTex, uv + vec2(-offset.x,  offset.y)).rgb;
    result += texture(colorTex, uv + vec2( offset.x,  offset.y)).rgb;

    fragColor = vec4(result / 4.0, 1.0);
}