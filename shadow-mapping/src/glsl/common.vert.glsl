#version 330 core

struct Light {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    Light light;
    vec3 position;
};

struct DirectionalLight {
    Light light;
    vec3 direction;
};

struct SpotLight {
    Light light;
    vec3 position;
    vec3 direction;
    vec2 borders;
};

struct Material {
    vec3 position;
    vec3 normal;
    vec3 color;
    vec3 shininess;
};

struct Camera {
    vec3 position;
    mat4 view;
};

// Algorithms for:
// calculation the light (ambient + diffuse + specular) from
// spot light
// directional light
// point light
vec3 AccumSpotLight(
    in SpotLight light_source,
    in Material obj
) {
    return vec3(0.0);
}

vec3 AccumPointLight(
    in PointLight light_source,
    in Material obj
) {
    return vec3(0.0);
}

vec3 AccumDirectionalLight(
    in DirectionalLight light_source,
    in Material obj
) {
    return vec3(0.0);
}

vec3 AccumAmbient(
    in vec3 ambient_intensity,
    in vec3 object_color
) {
    return ambient_intensity * object_color;
}

vec3 AccumDiffuse(
    in vec3 diffuse_intensity,
    in vec3 light_direction,
    in vec3 object_normal,
    in vec3 object_color
) {
    float diff = max(dot(object_normal, light_direction), 0.0);
    return diff * diffuse_intensity * object_color;
}

vec3 AccumSpecular(
    in vec3 specular_intensity,
    in vec3 light_direction,
    in vec3 camera_direction,
    in vec3 object_normal,
    in vec3 object_color,
    in vec3 object_shininess
) {
    vec3 reflection_direction = reflect(-light_direction, object_normal);
    vec3 specular = pow(vec3(max(dot(camera_direction, reflection_direction), 0.0)), object_shininess);
    return specular_intensity * specular * object_color;
}
