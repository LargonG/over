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

uniform struct DirectionalLight {
    sampler2D depth_map;
    vec3 direction;
    mat4 space;
} u_directional_light;

uniform struct PointLight {
    samplerCube depth_map;
    vec3 position;
    float far_plane;
} u_point_light;

uniform struct Camera {
    vec3 position;
} u_camera;

out vertex_output {
    vec3 position;
    vec3 normal;
    vec2 uv;

    vec4 sun_light_space_position;
    
    vec3 t_position;
    vec3 t_sun_light_direction;
    vec3 t_point_light_position;
    vec3 t_camera_position;
    mat3 tbn;
    flat int use;
} vs_out;

void main() {
    gl_Position = u_mvp.projection * u_mvp.view * u_mvp.model * vec4(a_position, 1.0);

    vs_out.position = vec3(u_mvp.model * vec4(a_position, 1.0));
    vs_out.normal = transpose(inverse(mat3(u_mvp.model))) * a_normal;
    vs_out.uv = a_uv;

    vs_out.sun_light_space_position = u_directional_light.space * vec4(vs_out.position, 1.0);
    
    vec3 bitangent = cross(a_normal, a_tangent);

    vec3 t = vec3(u_mvp.model * vec4(a_tangent, 0.0));
    vec3 b = vec3(u_mvp.model * vec4(bitangent, 0.0));
    vec3 n = vec3(u_mvp.model * vec4(a_normal, 0.0));
    
    vs_out.use = int(length(a_tangent) > 0);
    mat3 tbn = transpose(mat3(t, b, n));
    vs_out.tbn = tbn;
    vs_out.t_position = tbn * vs_out.position;
    vs_out.t_sun_light_direction = tbn * u_directional_light.direction;
    vs_out.t_point_light_position = tbn * u_point_light.position;
    vs_out.t_camera_position = tbn * u_camera.position;
}
