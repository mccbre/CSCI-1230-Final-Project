#version 330 core
in vec2 uv;

uniform sampler2D colorTex;
uniform sampler3D dayLUT;
uniform sampler3D sunsetLUT;
uniform sampler3D nightLUT;
uniform float lutSize;
uniform float gradingTime;

out vec4 fragColor;

void main(){
    vec4 original = texture(colorTex, uv);
    // convert RGB to LUT coord
    vec3 color = clamp(original.rgb, 0.0, 1.0);
    vec3 coord = (color * (lutSize - 1.0) + 0.5) / lutSize;
    // sample graded color, interpolation
    float t = clamp(gradingTime, 0.0, 1.0);
    vec3 graded;

    if (t <= 0.5) {
        // Day to Sunset
        vec3 day = texture(dayLUT, coord).rgb;
        vec3 sunset = texture(sunsetLUT, coord).rgb;

        graded = mix(day, sunset, t * 2.0);
    } else {
        // Sunset to Night
        vec3 sunset = texture(sunsetLUT, coord).rgb;
        vec3 night = texture(nightLUT, coord).rgb;

        graded = mix(sunset, night, (t - 0.5) * 2.0);
    }
    fragColor = vec4(graded, original.a);
}