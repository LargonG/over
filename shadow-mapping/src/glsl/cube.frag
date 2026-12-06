#version 330 core

#define PI 3.14

uniform sampler2D u_depth_map_material;

uniform vec3 u_light_position;
uniform vec3 u_camera_position;

in vertex_output {
    vec3 position;
    vec3 normal;
    vec2 uv;
    vec4 light_space_position;
} vs_out;

out vec4 o_color;

float calculate_shadow(vec4 position) {
    vec3 projection_position = position.xyz / position.w;
    projection_position = (projection_position + 1.0) / 2.0;
    
    float actual_depth = projection_position.z;

    float shadow = 0.0;
    vec2 texel_size = 1.0 / textureSize(u_depth_map_material, 0);
    int k = 10;
    float delta = 2.0 * PI / k;
    for (int i = 0; i < k; i++) {
        float angle = delta * i;
        vec2 offset = normalize(vec2(
            cos(angle),
            sin(angle)
        )) * texel_size;
        float depth = texture(u_depth_map_material, projection_position.xy + offset).r;
        shadow += actual_depth < 1.0 && actual_depth > depth ? 1.0 : 0.0;
    }

    shadow /= k;

    return shadow;
}

void main() {
    // float depth_value = texture(u_depth_map_material, vs_out.uv).r;
    // o_color = vec4(vec3(depth_value), 1.0);

    vec3 color = vec3(0.8, 0.7, 0.4);
    vec3 normal = normalize(vs_out.normal);
    vec3 light_color = vec3(1.0);

    vec3 ambient_light = 0.15 * light_color;

    vec3 light_direction = normalize(u_light_position - vs_out.position);
    float diffuse = max(dot(light_direction, normal), 0.0);
    vec3 diffuse_light = diffuse * light_color;

    vec3 camera_direction = normalize(u_camera_position - vs_out.position);
    vec3 halfway_direction = normalize(light_direction + camera_direction);
    float specular = pow(max(dot(normal, halfway_direction), 0.0), 64.0);
    vec3 specular_light = specular * light_color;

    float shadow = calculate_shadow(vs_out.light_space_position);
    vec3 result_light = ambient_light + (1.0 - shadow) * (diffuse_light + specular_light);
    
    vec3 result_color = result_light * color;

    o_color = vec4(result_color, 1.0);

    float rgamma = 1 / 2.2;
    o_color.xyz = pow(o_color.xyz, vec3(rgamma));
}
