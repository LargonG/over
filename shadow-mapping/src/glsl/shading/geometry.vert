#version 440 core

uniform struct MVP {
    mat4 projection;
    mat4 view;
    mat4 model;
} u_mvp;

uniform struct Camera {
    vec3 position;
} u_camera;

mat3 get_tbn(vec3 normal, vec3 tangent, mat3 model) {
    mat3 inv_model = transpose(inverse(model));

    vec3 n = normalize(inv_model * normal);
    vec3 t = vec3(0.0);
    if (length(tangent) > 0) {
        t = normalize(model * tangent);
        t = normalize(t - n * dot(t, n));
    }
    vec3 b = cross(n, t);

    return mat3(t, b, n);
}

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec3 a_normal;
layout(location = 3) in vec3 a_tangent;

out VS_OUT {
    vec3 position;
    vec2 uv;

    mat3 tbn;
} vs_out;

void main() {
    vec4 position = u_mvp.model * vec4(a_position, 1.0);
    mat3 tbn = get_tbn(a_normal, a_tangent, mat3(u_mvp.model));
    mat3 itbn = transpose(tbn);

    vs_out.position = position.xyz;
    vs_out.uv = a_uv;
    vs_out.tbn = tbn;

    gl_Position = u_mvp.projection * u_mvp.view * position;
}
