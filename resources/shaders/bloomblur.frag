#version 330 core
in vec2 uv;

uniform sampler2D colorTex;
uniform bool horizontal;

out vec4 fragColor;

const float weights[5] = float[](
    0.227027,
    0.1945946,
    0.1216216,
    0.054054,
    0.016216
);

void main(){
    vec2 texelSize = 1.0 / vec2(textureSize(colorTex, 0)); // for reading texture coords from uv coord
    vec2 direction = horizontal ? vec2(texelSize.x, 0.0) : vec2(0.0, texelSize.y);
    vec3 result = texture(colorTex, uv).rgb * weights[0];
    for (int i = 1; i < 5; ++i) {
        vec2 offset = direction * float(i);

        result += texture(colorTex, uv + offset).rgb * weights[i];
        result += texture(colorTex, uv - offset).rgb * weights[i];
    }
    fragColor = vec4(result, 1.0);
}