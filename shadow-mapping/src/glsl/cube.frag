#version 440 core

#define PI 3.14

uniform struct Material {
    sampler2D normal_map;
    sampler2D displacement_map;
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
    mat3 tbn;
    flat int use;
} vs_out;

out vec4 o_color;

vec3 get_normal(vec2 uv) {
    vec3 first = int(vs_out.use == 0) * vs_out.normal;
    vec3 normal = texture(u_material.normal_map, uv).rgb * 2.0 - 1.0;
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

vec3 calc_diffuse(vec3 light_direction, vec3 normal, vec3 light) {
    float diffuse = max(dot(light_direction, normal), 0.0);
    return diffuse * light;
}

vec3 calc_specular(vec3 camera_direction, vec3 light_direction, vec3 normal, vec3 light) {
    vec3 halfway_direction = normalize(light_direction + camera_direction);
    float specular = max(dot(halfway_direction, normal), 0.0);
    specular = pow(specular, 64.0);
    return specular * light;
}

vec3 calc_blin_phong(vec3 camera_direction, vec3 light_direction, vec3 normal, vec3 light, float shadow) {
    vec3 ambient_light = 0.15 * light;
    vec3 diffuse_light = calc_diffuse(light_direction, normal, light);
    vec3 specular_light = calc_specular(camera_direction, light_direction, normal, light);

    return ambient_light + (1.0 - shadow) * (diffuse_light + specular_light);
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

// vec2 parallax_mapping(
//     in vec2 uv, 
//     in vec3 fragment_position, 
//     in vec3 camera_position, 
//     in float max_height,
//     out vec3 delta) {
//     const float samples = 20;
//     vec3 camera_direction = normalize(camera_position - fragment_position);

//     // float layer_depth = 1.0 / samples;
//     // float current_layer_depth = 0.0;
//     // vec2 p = camera_direction.xy * max_height;
//     // vec2 delta_uv = p / samples;

//     // vec2 current_uv = uv;
//     // float current_depth_map_value = texture(u_material.displacement_map, current_uv).r;

//     // while (current_layer_depth < current_depth_map_value) {
//     //     current_uv -= delta_uv;
//     //     current_depth_map_value = texture(u_material.displacement_map, current_uv).r;
//     //     current_layer_depth += layer_depth;
//     // }

//     // return current_uv;

//     vec3 start_position = fragment_position + camera_direction * max_height;
//     vec3 ray = fragment_position - start_position;

//     for (float i = 0; i <= samples; i++) {
//         float p = i / samples;
//         delta = ray * p;

//         vec3 sample_position = start_position + delta;
//         vec2 sample_uv = uv - vec2(delta);
//         float height = 1.0 - texture(u_material.displacement_map, sample_uv).r;

//         if (sample_position.z < height) {
//             break;
//         }
//     }

//     return uv - vec2(delta);
// }


vec2 parallax_mapping(
    in vec2 uv,
    in vec3 fragment_position,
    in vec3 camera_position,
    in float max_height
) {
    // Он делает вглубь, я пытаюсь сделать наружу.
    const float min_samples = 8;
    const float max_samples = 100;

    vec3 camera_direction = normalize(camera_position - fragment_position);
    float samples = mix(min_samples, max_samples, abs(dot(vec3(0.0, 0.0, 1.0), camera_direction)));
    vec2 start_position = fragment_position.xy - camera_direction.xy / camera_direction.z * max_height;
    vec2 ray = fragment_position.xy - start_position;

    vec2 current_uv = uv;
    float current_uv_height = texture(u_material.displacement_map, current_uv).r;
    float current_height = 1.0;

    float t = 1.0 / samples;
    vec2 delta = -ray * t;

    while (current_height > current_uv_height) {
        current_uv += delta;
        current_height -= t;
        current_uv_height = texture(u_material.displacement_map, current_uv).r;
    }

    vec2 previous_uv = current_uv - delta;
    float previous_height = current_height + t;
    float previous_uv_height = texture(u_material.displacement_map, previous_uv).r;

    float after_height = current_uv_height - current_height;
    float before_height = previous_height - previous_uv_height;

    float w = after_height / (after_height + before_height);

    vec2 result_uv = previous_uv * w + current_uv * (1.0 - w);

    return result_uv;
}

void main() {
    vec3 color = vec3(0.8, 0.7, 0.4);
    vec3 offset;
    vec2 uv = parallax_mapping(vs_out.uv, vs_out.t_position, vs_out.t_camera_position, 0.015);
    if (uv.x < 0 || uv.y < 0 || uv.x > 1.0 || uv.y > 1.0) {
        discard;
    }

    // vec2 uv = parallax_mapping(vs_out.uv, vs_out.t_position, vs_out.t_camera_position, 0.1, offset);

    // vec2 uv = vs_out.uv + float(vs_out.use != 0) * vec2(-offset);

    vec3 normal = get_normal(uv);

    vec3 sun_light = vec3(0.5);
    vec3 point_light = vec3(0.5);

    vec3 sun_light_direction = normalize(get_sun_light_direction());
    vec3 point_light_direction = normalize(get_point_light_position() - get_position());
    vec3 camera_direction = normalize(get_camera_position() - get_position());

    float sun_shadow = calculate_directional_light_shadow(vs_out.sun_light_space_position, vs_out.position);
    float point_shadow = calculate_point_light_shadow(vs_out.position);

    vec3 result_light =
    calc_blin_phong(camera_direction, sun_light_direction, normal, sun_light, sun_shadow) +
    calc_blin_phong(camera_direction, point_light_direction, normal, point_light, point_shadow);

    o_color = vec4(result_light * color, 1.0);

    float rgamma = 1 / 2.2;
    o_color.xyz = pow(o_color.xyz, vec3(rgamma));

}
