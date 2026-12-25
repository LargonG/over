#version 330 core 

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec3 a_normal;
layout(location = 3) in vec3 a_tangent;

uniform struct MVP {
    mat4 model;
    mat4 view;
    mat4 projection;
} u_mvp;

uniform struct Light {
    mat4 space;
} u_light;

out vertex_output {
    vec3 position;
    vec3 normal;
    vec2 uv;
    vec4 light_space_position;
    mat3 tbn;
    flat int use;
} vs_out;

void main() {
    gl_Position = u_mvp.projection * u_mvp.view * u_mvp.model * vec4(a_position, 1.0);

    vec3 bitangent = cross(a_normal, a_tangent);

    vec3 t = vec3(u_mvp.model * vec4(a_tangent, 0.0));
    vec3 b = vec3(u_mvp.model * vec4(bitangent, 0.0));
    vec3 n = vec3(u_mvp.model * vec4(a_normal, 0.0));
    
    vs_out.use = int(length(a_tangent) > 0);
    vs_out.tbn = mat3(t, b, n);
    vs_out.position = vec3(u_mvp.model * vec4(a_position, 1.0));
    vs_out.normal = transpose(inverse(mat3(u_mvp.model))) * a_normal;
    vs_out.uv = a_uv;
    vs_out.light_space_position = u_light.space * vec4(vs_out.position, 1.0);
}
