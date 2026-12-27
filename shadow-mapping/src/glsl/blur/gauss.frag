#version 440 core
#define GAUSS_SIZE 3

uniform sampler2D u_brightness;

const float u_offsets[GAUSS_SIZE] = float[](0.0, 1.3846153846, 3.2307692308);
const float u_weights[GAUSS_SIZE] = float[](0.2270270270, 0.3162162162, 0.0702702703);
uniform vec2 u_offset;

vec3 gauss_blur(vec2 uv, vec2 direction) {
    vec2 texel_size = 1.0 / textureSize(u_brightness, 0).xy;
    vec3 result_color = texture(u_brightness, uv).rgb * u_weights[0];

    for (int i = 1; i < GAUSS_SIZE; i++) {
        float w = u_weights[i];
        float offset = u_offsets[i];
        vec2 shift = texel_size * offset * direction;
        result_color += (texture(u_brightness, uv + shift).rgb + texture(u_brightness, uv - shift).rgb) * w;
    }

    return result_color;
}

in VS_OUT {
    vec3 position;
    vec2 uv;
} fs_in;

out vec3 o_color;

void main() {
    o_color = gauss_blur(fs_in.uv, u_offset);
}
