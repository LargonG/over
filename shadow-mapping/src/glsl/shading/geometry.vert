#version 440 core

uniform struct MVP {
    mat4 projection;
    mat4 view;
    mat4 model;
} u_mvp;

uniform struct Camera {
    vec3 position;
} u_camera;

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec3 a_normal;
layout(location = 3) in vec3 a_tangent;

out VS_OUT {
    vec3 position;
    vec2 uv;

    vec3 t_position;
    vec3 t_camera_position;

    mat3 tbn;
} vs_out;

void main() {
    vec3 bitangent = cross(a_normal, a_tangent);

    vec3 t = (u_mvp.model * vec4(a_tangent, 1.0)).xyz;
    vec3 b = (u_mvp.model * vec4(bitangent, 1.0)).xyz;
    vec3 n = (u_mvp.model * vec4(a_normal , 1.0)).xyz;
    mat3 tbn = mat3(t, b, n);
    mat3 itbn = transpose(tbn);

    vec4 position = u_mvp.model * vec4(a_position, 1.0);

    vs_out.position = position.xyz;
    vs_out.uv = a_uv;
    vs_out.t_position = itbn * position.xyz;
    vs_out.t_camera_position = itbn * u_camera.position;
    vs_out.tbn = tbn;

    gl_Position = u_mvp.projection * u_mvp.view * position;
}
