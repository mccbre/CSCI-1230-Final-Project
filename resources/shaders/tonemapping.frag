#version 330 core
in vec2 uv;

uniform sampler2D colorTex;
uniform float exposure;
uniform bool enableHDR;

out vec4 fragColor;

void main()
{
    vec4 original = texture(colorTex, uv);
    vec3 color = original.rgb;

    if (enableHDR) {
        // HDR tone mapping
        color = max(color, vec3(0.0));
        color = vec3(1.0) - exp(-color * exposure);
    }
    else {
        // LDR clamping
        color = clamp(color, 0.0, 1.0);
    }

    fragColor = vec4(color, original.a);
}