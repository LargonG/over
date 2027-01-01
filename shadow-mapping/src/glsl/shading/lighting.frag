#version 440 core

#define PI 3.14159265359

uniform struct GBuffer {
    sampler2D position;
    sampler2D normal;
    sampler2D albedo;
    sampler2D visual;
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
    const float bias = 0.02;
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
        shadow += actual_depth < 1.0 && actual_depth > depth + bias ? 1.0 : 0.0;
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

// One refers to ratio of microfacets aligned to halfway vector
// Another - to ratio of self shadowing
// And the last one - to ratio of reflected light

float trowbridge_reitz_ggx(float NdotH, float roughness) {
    const float eps = 0.0001;
    const float bias = pow(eps, 3.0);
    float a = max(roughness * roughness, eps);

    float a2 = a * a;
    float NdotH2 = NdotH * NdotH;
    float denom = NdotH2 * (a2 - 1.0) + 1.0; // if a2 = 0: 1 * (-1) + 1 = -1 + 1 = 0
    float denom2 = denom * denom; // = 0
    float first = a2; 
    float second = max(PI * denom2, bias);

    return first / second;
}

float normal_distribution_function(float NdotH, float roughness) {
    return trowbridge_reitz_ggx(NdotH, roughness);
}

float schlick_ggx(float NdotV, float roughness) {
    float k = pow(roughness + 1.0, 2.0) / 8.0;

    return NdotV / (NdotV * (1.0 - k) + k);
}

float geometry_function(float NdotV, float NdotL, float roughness) {
    return schlick_ggx(NdotV, roughness) * schlick_ggx(NdotL, roughness);
}

vec3 fresnel_equation(float HdotV, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - HdotV, 0.0, 1.0), 5.0);
}

vec3 calculate_point_light_radiance(
    vec3 light_ray, vec3 light_color
) {
    float dist = length(light_ray);
    float attenuation = 1.0 / (dist);
    return light_color * attenuation;
}

vec3 calculate_light(
    float NdotV, float NdotL, float NdotH, float HdotV,
    vec3 radiance,
    vec3 surface_color, float roughness, float metalness,
    float shadow
) {
    vec3 F0 = mix(vec3(0.04), surface_color, metalness);
    vec3 F = fresnel_equation(HdotV, F0);
    
    vec3 kS = F;
    vec3 kD = (1.0 - kS) * (1.0 - metalness);
    
    float D = normal_distribution_function(NdotH, roughness);
    float G = geometry_function(NdotV, NdotL, roughness);

    vec3 fr = kD * surface_color / PI + (F * D * G) / (4.0 * NdotV * NdotL + 0.01);

    return (1.0 - shadow) * fr * radiance * NdotL;
}

vec3 calculate_ambient_light(
    vec3 surface_color, vec3 ambient_light,
    float ambient_intensity, float ambient_occlusion
) {
    return ambient_intensity * ambient_occlusion * surface_color * ambient_light;
}

vec3 get_brightness(vec3 hdr_color, float border) {
    float brightness = dot(hdr_color, vec3(0.2126, 0.7152, 0.0722));
    return hdr_color * clamp(brightness / border - 0.5, 0.0, 1.0);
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
    float roughness = texture(u_gbuffer.visual, fs_in.uv).r;
    float metalness = texture(u_gbuffer.visual, fs_in.uv).g;
    float ambient_intensity = texture(u_gbuffer.visual, fs_in.uv).b;

    const float eps = 0.0001;
    if (length(normal) < eps) {
        o_light = color;
        o_bright = get_brightness(color, u_brightness_border);
        return;
    }
    normal = normalize(normal);

    vec3 sun_direction = normalize(u_sun.direction);
    vec3 lamp_ray = u_lamp.position - position;
    vec3 lamp_direction = normalize(lamp_ray);
    vec3 camera_ray = u_camera.position - position;
    vec3 camera_direction = normalize(camera_ray);
    vec3 lamp_halfway_direction = normalize(camera_direction + lamp_direction);
    vec3 sun_halfway_direction = normalize(camera_direction + sun_direction);

    float sun_shadow = calc_sun_shadow(
        u_sun.depth_map, position, camera_ray, u_sun.space, u_sun.far_plane
    );
    float lamp_shadow = calc_lamp_shadow(
        u_lamp.depth_map, position, camera_ray, lamp_ray, u_lamp.far_plane
    );

    vec3 lamp_radiance = calculate_point_light_radiance(lamp_ray, u_lamp.light);
    vec3 sun_radiance = u_sun.light;

    float NdotV = max(dot(normal, camera_direction), 0.0);
    float lamp_NdotL = max(dot(normal, lamp_direction), 0.0);
    float lamp_NdotH = max(dot(normal, lamp_halfway_direction), 0.0);
    float lamp_HdotV = max(dot(lamp_halfway_direction, camera_direction), 0.0);

    float sun_NdotL = max(dot(normal, sun_direction), 0.0);
    float sun_NdotH = max(dot(normal, sun_halfway_direction), 0.0);
    float sun_HdotV = max(dot(sun_halfway_direction, camera_direction), 0.0);

    vec3 hdr_color 
    =  calculate_light(
        NdotV, lamp_NdotL, lamp_NdotH, lamp_HdotV,
        lamp_radiance,
        color, roughness, metalness,
        lamp_shadow
        )
    + calculate_light(
        NdotV, sun_NdotL, sun_NdotH, sun_HdotV,
        sun_radiance,
        color, roughness, metalness,
        sun_shadow
    ) + calculate_ambient_light(
        color, u_sun.light, ambient_intensity, ambient_occlusion
    );

    o_light = hdr_color;
    o_bright = get_brightness(hdr_color, u_brightness_border);
}
