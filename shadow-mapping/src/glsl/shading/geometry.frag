#version 440 core

uniform struct Material {
    sampler2D diffuse_map;
    sampler2D normal_map;
    sampler2D displacement_map;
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

vec2 parallax_mapping(
    in sampler2D height_map,
    in vec2 uv,
    in vec3 fragment_position,
    in vec3 camera_position,
    in float max_height
) {
    const float min_samples = 8;
    const float max_samples = 48;

    vec3 camera_direction = normalize(camera_position - fragment_position);
    float samples = mix(max_samples, min_samples, abs(dot(vec3(0.0, 0.0, 1.0), camera_direction)));
    
    vec3 end_position = fragment_position - camera_direction / max(camera_direction.z, 0.001) * max_height;
    vec3 ray = end_position - fragment_position;

    vec2 current_uv = uv;
    float current_uv_height = texture(height_map, current_uv).r;
    float current_height = 1.0;

    float t = 1.0 / samples;
    vec2 delta = ray.xy * t;
    float dh = -t;

    for (float i = 0; i <= samples; i++) {
        current_uv += delta;
        current_height += dh;
        current_uv_height = texture(height_map, current_uv).r;
        if (current_height < current_uv_height) {
            break;
        }
    }

    vec2 previous_uv = current_uv - delta;
    float previous_height = current_height - dh;
    float previous_uv_height = texture(height_map, previous_uv).r;

    float after_height = current_uv_height - current_height;
    float before_height = previous_height - previous_uv_height;

    float w = after_height / (after_height + before_height);

    vec2 result_uv = previous_uv * w + current_uv * (1.0 - w);

    return result_uv;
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

    vec2 uv = float(u_material.is_active != 0)
            * parallax_mapping(
                u_material.displacement_map,
                fs_in.uv, itbn * fs_in.position,
                itbn * u_camera.position,
                u_material.max_height
            )
            + float(u_material.is_active == 0) * fs_in.uv;
    vec3 offset = float(u_material.is_active != 0)
            * vec3(
                uv - fs_in.uv,
                (texture(u_material.displacement_map, uv).r - 1.0) * u_material.max_height
            );
    if (uv.x < 0 || uv.y < 0 || uv.x > 1.0 || uv.y > 1.0) {
        discard;
    }
    
    vec3 normal = float(u_material.is_active != 0) * (texture(u_material.normal_map, uv).rgb * 2.0 - 1.0)
                + float(u_material.is_active == 0) * vec3(0.0, 0.0, 1.0);
    vec3 color = float(u_material.is_active != 0) * pow(texture(u_material.diffuse_map, uv).rgb, vec3(2.2))
               + float(u_material.is_active == 0) * vec3(0.8, 0.7, 0.4);
    float specular_intensity = 64.0;

    vec3 scale = vec3(length(u_mvp.model[0].xyz), length(u_mvp.model[1].xyz), length(u_mvp.model[2].xyz));
    o_position = fs_in.position + tbn * offset * scale;
    o_normal = normalize(tbn * normal);
    o_albedo.rgb = color;
    o_albedo.a = specular_intensity;
    o_visuals = vec3(u_material.roughness, u_material.metalness, 0.15);
}
