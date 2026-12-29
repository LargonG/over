#version 440 core

#define PI 3.14

uniform struct GBuffer {
    sampler2D position;
    sampler2D normal;
    sampler2D albedo;
    sampler2D ssao;
} u_gbuffer;

uniform struct DirectionalLight {
    sampler2D depth_map;
    vec3 light;
    vec3 direction;
    mat4 space;
    float far_plane;
} u_sun;

uniform struct PointLight {
    samplerCube depth_map;
    vec3 light;
    vec3 position;
    float far_plane;
} u_lamp;

uniform struct Camera {
    vec3 position;
} u_camera;

uniform float u_brightness_border;

vec3 calc_diffuse(vec3 light_direction, vec3 normal, vec3 light) {
    float diffuse = max(dot(light_direction, normal), 0.0);
    return diffuse * light;
}

vec3 calc_specular(vec3 camera_direction, vec3 light_direction, vec3 normal, vec3 light, float specular_intensity) {
    vec3 halfway_direction = normalize(light_direction + camera_direction);
    float specular = max(dot(halfway_direction, normal), 0.0);
    specular = pow(specular, specular_intensity);
    return specular * light;
}

vec3 calc_blin_phong(
    vec3 camera_direction,
    vec3 light_direction,
    vec3 normal,
    vec3 light,
    float shadow,
    float specular_intensity,
    float ambient_occlusion
) {
    vec3 ambient_light = 0.15 * (1.0 - ambient_occlusion) * light;
    vec3 diffuse_light = calc_diffuse(light_direction, normal, light);
    vec3 specular_light = calc_specular(camera_direction, light_direction, normal, light, specular_intensity);

    return ambient_light + (1.0 - shadow) * (diffuse_light + specular_light);
}

float calc_sun_shadow(
    sampler2D depth_map,
    vec3 position,
    vec3 camera_ray,
    mat4 space,
    float far_plane) {
        // todo bugfix: rewrite
    vec4 light_space_position = space * vec4(position, 1.0);

    vec3 projection_position = light_space_position.xyz / light_space_position.w;
    projection_position = (projection_position + 1.0) / 2.0;
    
    float actual_depth = projection_position.z;

    float shadow = 0.0;
    vec2 texel_size = 1.0 / textureSize(depth_map, 0);
    int k = 10;
    float delta = 2.0 * PI / k;
    float view_distance = length(camera_ray);

    for (int i = 0; i < k; i++) {
        float angle = delta * i;
        vec2 offset = vec2(
            cos(angle),
            sin(angle)
        ) * texel_size;
        float depth = texture(depth_map, projection_position.xy + offset).r;
        shadow += actual_depth < 1.0 && actual_depth > depth ? 1.0 : 0.0;
    }

    shadow /= k;

    return clamp(shadow, 0.0, 0.99);
}

float calc_lamp_shadow(
    samplerCube depth_map,
    vec3 position,
    vec3 camera_ray,
    vec3 lamp_ray,
    float far_plane) {
    const int samples = 20;
    vec3 offsets[samples] = vec3[](
        vec3( 1,  1,  1), vec3( 1, -1,  1), vec3(-1, -1,  1), vec3(-1,  1,  1), 
        vec3( 1,  1, -1), vec3( 1, -1, -1), vec3(-1, -1, -1), vec3(-1,  1, -1),
        vec3( 1,  1,  0), vec3( 1, -1,  0), vec3(-1, -1,  0), vec3(-1,  1,  0),
        vec3( 1,  0,  1), vec3(-1,  0,  1), vec3( 1,  0, -1), vec3(-1,  0, -1),
        vec3( 0,  1,  1), vec3( 0, -1,  1), vec3( 0, -1, -1), vec3( 0,  1, -1)
    );

    float camera_distance = length(camera_ray);
    float bias    = 0.05;
    float offset_radius = (1.0 + camera_distance / far_plane) / 100.0;
    float shadow  = 0.0;
    float current_depth = length(lamp_ray);
    for (int i = 0; i < samples; i++) {
        float depth = texture(depth_map, -lamp_ray + offsets[i] * offset_radius).r * far_plane; 

        shadow += current_depth - bias > depth ? 1.0 : 0.0;
    }

    shadow /= float(samples);

    return clamp(shadow, 0.0, 0.99);
}

in VS_OUT {
    vec3 position;
    vec2 uv;
} fs_in;

layout(location = 0) out vec3 o_light;
layout(location = 1) out vec3 o_bright;

void main() {
    vec3 position = texture(u_gbuffer.position, fs_in.uv).rgb;
    vec3 normal = texture(u_gbuffer.normal, fs_in.uv).rgb;
    vec3 color = texture(u_gbuffer.albedo, fs_in.uv).rgb;
    float specular_intensity = texture(u_gbuffer.albedo, fs_in.uv).a;
    float ambient_occlusion = texture(u_gbuffer.ssao, fs_in.uv).r;

    vec3 sun_direction = normalize(u_sun.direction);
    vec3 lamp_ray = u_lamp.position - position;
    vec3 lamp_direction = normalize(lamp_ray);
    vec3 camera_ray = u_camera.position - position;
    vec3 camera_direction = normalize(camera_ray);

    float sun_shadow = calc_sun_shadow(
        u_sun.depth_map, position, camera_ray, u_sun.space, u_sun.far_plane
    );
    float lamp_shadow = calc_lamp_shadow(
        u_lamp.depth_map, position, camera_ray, lamp_ray, u_lamp.far_plane
    );

    vec3 result_light =
    calc_blin_phong(camera_direction, sun_direction, normal, u_sun.light, sun_shadow, specular_intensity, ambient_occlusion) +
    calc_blin_phong(camera_direction, lamp_direction, normal, u_lamp.light, lamp_shadow, specular_intensity, ambient_occlusion);

    vec3 hdr_color = result_light * color;

    float brightness = dot(hdr_color, vec3(0.2126, 0.7152, 0.0722));
    o_light = hdr_color;
    o_bright = hdr_color * clamp(brightness / u_brightness_border - 0.5, 0.0, 1.0);
}
