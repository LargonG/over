#version 440 core

#define PI 3.14

uniform struct DirectionalLight {
    sampler2D depth_map;
    vec3 direction;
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
    vec4 light_space_position;
} vs_out;

out vec4 o_color;

float calculate_directional_light_shadow(vec4 position) {
    vec3 projection_position = position.xyz / position.w;
    projection_position = (projection_position + 1.0) / 2.0;
    
    float actual_depth = projection_position.z;

    float shadow = 0.0;
    vec2 texel_size = 1.0 / textureSize(u_directional_light.depth_map, 0);
    int k = 10;
    float delta = 2.0 * PI / k;
    for (int i = 0; i < k; i++) {
        float angle = delta * i;
        vec2 offset = normalize(vec2(
            cos(angle),
            sin(angle)
        )) * texel_size;
        float depth = texture(u_directional_light.depth_map, projection_position.xy + offset).r;
        shadow += actual_depth < 1.0 && actual_depth > depth ? 1.0 : 0.0;
    }

    shadow /= k;

    return shadow;
}

vec4 calculate_directional_light_value() {
    vec3 color = vec3(0.8, 0.7, 0.4);
    vec3 normal = normalize(vs_out.normal);
    vec3 light_color = vec3(0.5);

    vec3 ambient_light = 0.15 * light_color;

    vec3 light_direction = normalize(u_directional_light.direction);
    float diffuse = max(dot(light_direction, normal), 0.0);
    vec3 diffuse_light = diffuse * light_color;

    vec3 camera_direction = normalize(u_camera.position - vs_out.position);
    vec3 halfway_direction = normalize(light_direction + camera_direction);
    float specular = pow(max(dot(normal, halfway_direction), 0.0), 64.0);
    vec3 specular_light = specular * light_color;

    float shadow = calculate_directional_light_shadow(vs_out.light_space_position);
    vec3 result_light = ambient_light + (1.0 - shadow) * (diffuse_light + specular_light);
    
    vec3 result_color = result_light * color;

    return vec4(result_color, 1.0);
}


float calculate_point_light_shadow(vec3 position) {
    vec3 relative_position = position - u_point_light.position;
    float current_depth = length(relative_position);

    float shadow  = 0.0;
    float bias    = 0.05; 
    float samples = 4.0;
    float offset  = 0.1;
    for(float x = -offset; x < offset; x += offset / (samples * 0.5)) {
        for(float y = -offset; y < offset; y += offset / (samples * 0.5)) {
            for(float z = -offset; z < offset; z += offset / (samples * 0.5)) {
            float depth = texture(u_point_light.depth_map, relative_position + vec3(x, y, z)).r * u_point_light.far_plane; 

            shadow += current_depth - bias > depth ? 1.0 : 0.0;
            }
        }
    }
    shadow /= (samples * samples * samples);

    return shadow;
}

vec4 calculate_point_light_value() {
    vec3 color = vec3(0.8, 0.7, 0.4);
    vec3 normal = normalize(vs_out.normal);
    vec3 light_color = vec3(0.5);

    vec3 ambient_light = 0.15 * light_color;

    vec3 light_direction = normalize(u_point_light.position - vs_out.position);
    float diffuse = max(dot(light_direction, normal), 0.0);
    vec3 diffuse_light = diffuse * light_color;

    vec3 camera_direction = normalize(u_camera.position - vs_out.position);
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
