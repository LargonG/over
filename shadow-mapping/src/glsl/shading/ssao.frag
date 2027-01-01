#version 440 core
#define SAMPLES_SIZE 8

uniform struct MVP {
    mat4 projection;
    mat4 view;
} u_mvp;

uniform struct GBuffer {
    sampler2D position;
    sampler2D normal;
} u_gbuffer;

uniform struct SSAO {
    vec3 samples[SAMPLES_SIZE];
    sampler2D noise;
    float radius;
    float bias;
} u_ssao;

mat3 get_tbn(vec3 normal, vec3 tangent) {
    vec3 n = normalize(normal);
    vec3 t = normalize(tangent);
    t = normalize(t - n * dot(t, n));
    vec3 b = cross(n, t);

    return mat3(t, b, n);
}

const vec2 scale = vec2(textureSize(u_gbuffer.position, 0)) / vec2(textureSize(u_ssao.noise, 0));

in VS_OUT {
    vec3 position;
    vec2 uv;
} fs_in;

layout(location = 0) out float ambient_occlusion;

void main() {
    vec3 position = texture(u_gbuffer.position, fs_in.uv).xyz;
    vec3 normal = texture(u_gbuffer.normal, fs_in.uv).xyz;
    vec3 noise = texture(u_ssao.noise, fs_in.uv * scale).xyz;

    mat3 tbn = get_tbn(normal, noise);
    ambient_occlusion = 0.0;
    for (int i = 0; i < SAMPLES_SIZE; i++) {
        vec3 sample_position = position + u_ssao.radius * tbn * u_ssao.samples[i];
        vec4 sample_view_position = u_mvp.view * vec4(sample_position, 1.0);
        vec4 sample_proj_position = u_mvp.projection * sample_view_position;
        sample_proj_position.xyz /= sample_proj_position.w;
        sample_proj_position.xyz = (sample_proj_position.xyz + 1.0) / 2.0;

        vec3 actual_position = texture(u_gbuffer.position, sample_proj_position.xy).xyz;
        vec4 actual_view_position = u_mvp.view * vec4(actual_position, 1.0);

        float w = smoothstep(0.0, 1.0, u_ssao.radius / length(position - actual_position));
        ambient_occlusion += (sample_view_position.z + u_ssao.bias <= actual_view_position.z ? 1.0 : 0.0) * w;
    }

    ambient_occlusion /= SAMPLES_SIZE;
    ambient_occlusion = 1.0 - ambient_occlusion;
}
