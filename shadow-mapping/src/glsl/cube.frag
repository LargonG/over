#version 440 core

#define PI 3.14

uniform struct Material {
    sampler2D normal_map;
} u_material;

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

in vertex_output {
    vec3 position;
    vec3 normal;
    vec2 uv;

    vec4 sun_light_space_position;
    
    vec3 t_position;
    vec3 t_sun_light_direction;
    vec3 t_point_light_position;
    vec3 t_camera_position;
    flat int use;
} vs_out;

out vec4 o_color;

vec3 get_normal() {
    vec3 first = int(vs_out.use == 0) * vs_out.normal;
    vec3 normal = texture(u_material.normal_map, vs_out.uv).rgb * 2.0 - 1.0;
    vec3 second = int(vs_out.use != 0) * normal;
    return normalize(first + second);
}

vec3 get_position() {
    return int(vs_out.use == 0) * vs_out.position +
           int(vs_out.use != 0) * vs_out.t_position;
}

vec3 get_sun_light_direction() {
    return int(vs_out.use == 0) * u_directional_light.direction +
           int(vs_out.use != 0) * vs_out.t_sun_light_direction;
}

vec3 get_point_light_position() {
    return int(vs_out.use == 0) * u_point_light.position +
           int(vs_out.use != 0) * vs_out.t_point_light_position;
}

vec3 get_camera_position() {
    return int(vs_out.use == 0) * u_camera.position +
           int(vs_out.use != 0) * vs_out.t_camera_position;
}

float calculate_directional_light_shadow(vec4 position, vec3 abs_position) {
    vec3 projection_position = position.xyz / position.w;
    projection_position = (projection_position + 1.0) / 2.0;
    
    float actual_depth = projection_position.z;

    float shadow = 0.0;
    vec2 texel_size = 1.0 / textureSize(u_directional_light.depth_map, 0);
    int k = 10;
    float delta = 2.0 * PI / k;
    float view_distance = length(u_camera.position - abs_position);
    float offset_radius = (1.0 + view_distance / u_point_light.far_plane) / 0.75;
    for (int i = 0; i < k; i++) {
        float angle = delta * i;
        vec2 offset = vec2(
            cos(angle),
            sin(angle)
        ) * texel_size * offset_radius;
        float depth = texture(u_directional_light.depth_map, projection_position.xy + offset).r;
        shadow += actual_depth < 1.0 && actual_depth > depth ? 1.0 : 0.0;
    }

    shadow /= k;

    return clamp(shadow, 0.0, 0.99);
}

vec4 calculate_directional_light_value() {
    vec3 color = vec3(0.8, 0.7, 0.4);
    vec3 normal = get_normal();
    vec3 light_color = vec3(0.5);

    vec3 ambient_light = 0.15 * light_color;

    vec3 light_direction = normalize(get_sun_light_direction());
    float diffuse = max(dot(light_direction, normal), 0.0);
    vec3 diffuse_light = diffuse * light_color;

    vec3 camera_direction = normalize(get_camera_position() - get_position());
    vec3 halfway_direction = normalize(light_direction + camera_direction);
    float specular = pow(max(dot(normal, halfway_direction), 0.0), 64.0);
    vec3 specular_light = specular * light_color;

    float shadow = calculate_directional_light_shadow(vs_out.sun_light_space_position, vs_out.position);
    vec3 result_light = ambient_light + (1.0 - shadow) * (diffuse_light + specular_light);
    
    vec3 result_color = result_light * color;

    return vec4(result_color, 1.0);
}


float calculate_point_light_shadow(vec3 position) {
    vec3 relative_position = position - u_point_light.position;
    float current_depth = length(relative_position);

    const int samples = 20;
    vec3 offsets[samples] = vec3[](
        vec3( 1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1,  1,  1), 
        vec3( 1,  1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1,  1, -1),
        vec3( 1,  1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1,  1,  0),
        vec3( 1,  0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1,  0, -1),
        vec3( 0,  1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0,  1, -1)
    );


    float view_distance = length(u_camera.position - position);
    float bias    = 0.05;
    float offset_radius = (1.0 + view_distance / u_point_light.far_plane) / 100.0;
    float shadow  = 0.0;
    for (int i = 0; i < samples; i++) {
        float depth = texture(u_point_light.depth_map, relative_position + offsets[i] * offset_radius).r * u_point_light.far_plane; 

        shadow += current_depth - bias > depth ? 1.0 : 0.0;
    }

    shadow /= float(samples);

    return clamp(shadow, 0.0, 0.99);
}

vec4 calculate_point_light_value() {
    vec3 color = vec3(0.8, 0.7, 0.4);
    vec3 normal = get_normal();
    vec3 light_color = vec3(0.5);

    vec3 ambient_light = 0.15 * light_color;

    vec3 light_direction = normalize(get_point_light_position() - get_position());
    float diffuse = max(dot(light_direction, normal), 0.0);
    vec3 diffuse_light = diffuse * light_color;

    vec3 camera_direction = normalize(get_camera_position() - get_position());
    vec3 halfway_direction = normalize(light_direction + camera_direction);
    float specular = pow(max(dot(normal, halfway_direction), 0.0), 64.0);
    vec3 specular_light = specular * light_color;

    float shadow = calculate_point_light_shadow(vs_out.position);
    vec3 result_light = ambient_light + (1.0 - shadow) * (diffuse_light + specular_light);
    
    vec3 result_color = result_light * color;

    return vec4(result_color, 1.0);
}

void main() {
    o_color = calculate_point_light_value() + calculate_directional_light_value();

    float rgamma = 1 / 2.2;
    o_color.xyz = pow(o_color.xyz, vec3(rgamma));

}
