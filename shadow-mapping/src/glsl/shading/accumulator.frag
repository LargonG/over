#version 440 core

// HDR values
uniform struct Channels {
    sampler2D color;
    sampler2D brightness; 
} u_channels;

vec4 accumulate(vec3 position, vec2 uv) {
    vec4 color = texture(u_channels.color, uv);
    vec3 brightness = texture(u_channels.brightness, uv).rgb;

    return vec4(color.xyz + brightness, color.w);
}

vec3 tone_mapping(vec3 hdr_color, float exposure) {
    vec3 ldr_color = vec3(1.0) - exp(-hdr_color * exposure);
    return ldr_color;
}

vec3 gamma_correction(vec3 color, float gamma) {
    vec3 result = pow(color, vec3(1.0 / gamma));
    return result;
}

// Main function

in VS_OUT {
    vec3 position;
    vec2 uv;
} fs_in;

layout(location = 0) out vec4 o_color;

void main() {
    o_color = accumulate(fs_in.position, fs_in.uv);

    o_color.xyz = tone_mapping(o_color.xyz, 0.01);
    o_color.xyz = gamma_correction(o_color.xyz, 2.2);
}
