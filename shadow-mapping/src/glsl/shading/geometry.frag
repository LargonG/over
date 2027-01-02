#version 440 core

uniform struct Material {
    sampler2D diffuse_map;
    sampler2D normal_map;
    sampler2D displacement_map;
    sampler2D roughness_map;
    float max_height;
    int is_active;
    float roughness;
    float metalness;
} u_material;

uniform struct Camera {
    vec3 position;
} u_camera;

uniform struct MVP {
    mat4 projection;
    mat4 view;
    mat4 model;
} u_mvp;

vec3 parallax_mapping(
    in sampler2D height_map,
    in vec2 uv,
    in vec3 camera_ray,
    in float height_scale
) {
    const float min_samples = 4.0;
    const float max_samples = 40.0;

    float samples = mix(max_samples, min_samples, abs(dot(vec3(0.0, 0.0, 1.0), normalize(camera_ray))));

    vec3 ray = normalize(-camera_ray);

    ray = ray / max(abs(ray.z), 0.0001) * height_scale;
    ray.z /= height_scale;

    float t = 1.0 / samples;

    vec3 current_delta = vec3(0.0);
    float current_actual_height = 1.0;

    for (int i = 0; i < samples; i++) {
        float step_scale = min(abs(samples - i), 1.0);
        current_delta += ray * t * step_scale;
        current_actual_height = texture(height_map, uv + current_delta.xy).r;

        if (current_actual_height > 1.0 + current_delta.z) {
            current_delta += -ray * t * step_scale;

            if (i + 1 < samples) {
                ray *= t;
                t = 1.0 / (samples - i);
            } 
        }
    }
    
    current_actual_height = texture(height_map, uv + current_delta.xy).r;

    vec3 next_delta = current_delta + ray * t;
    float next_actual_height = texture(height_map, uv + next_delta.xy).r;

    float next_height_dx = abs(next_actual_height - (1.0 + next_delta.z));
    float current_height_dx = abs((1.0 + current_delta.z) - current_actual_height);

    float w = next_height_dx / max(next_height_dx + current_height_dx, 0.001);

    vec3 result_delta = current_delta * w + next_delta * (1.0 - w);

    return vec3(result_delta.xy, result_delta.z * height_scale);
}

mat3 normalize_tbn(mat3 tbn) {
    vec3 n = normalize(tbn[2]);
    vec3 t = vec3(0.0);
    if (length(tbn[0]) > 0) {
        t = normalize(tbn[0]);
        t = normalize(t - n * dot(t, n));
    }
    vec3 b = cross(n, t);
    return mat3(t, b, n);
}

in VS_OUT {
    vec3 position;
    vec2 uv;

    mat3 tbn;
} fs_in;

layout(location = 0) out vec3 o_position;
layout(location = 1) out vec3 o_normal;
layout(location = 2) out vec4 o_albedo;
layout(location = 3) out vec3 o_visuals;

void main() {
    mat3 tbn = normalize_tbn(fs_in.tbn);
    mat3 itbn = transpose(tbn);
    
    vec2 uv = fs_in.uv;
    vec3 offset = vec3(0.0);
    vec3 normal = vec3(0.0, 0.0, 1.0);
    vec3 color = vec3(1.00, 0.71, 0.29);
    float specular_intensity = 64.0;
    float roughness = u_material.roughness;

    if (u_material.is_active > 0) {
        vec3 camera_ray = itbn * (u_camera.position - fs_in.position);
        offset = parallax_mapping(
            u_material.displacement_map,
            fs_in.uv,
            camera_ray,
            u_material.max_height
        );
        uv += offset.xy;

        normal = texture(u_material.normal_map, uv).rgb * 2.0 - 1.0;
        color = pow(texture(u_material.diffuse_map, uv).rgb, vec3(2.2));
        roughness = texture(u_material.roughness_map, uv).r;
    }
    
    if (uv.x < 0 || uv.y < 0 || uv.x > 1.0 || uv.y > 1.0) {
        discard;
    }

    vec3 scale = vec3(length(u_mvp.model[0].xyz), length(u_mvp.model[1].xyz), length(u_mvp.model[2].xyz));
    o_position = fs_in.position + tbn * offset * scale;
    o_normal = normalize(tbn * normal);
    o_albedo.rgb = color;
    o_albedo.a = specular_intensity;
    o_visuals = vec3(roughness, u_material.metalness, 0.15);
}
