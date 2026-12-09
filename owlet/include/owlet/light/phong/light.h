#pragma once

#include <glm/glm.hpp>

namespace owlet::light::phong {

using glm::vec2;
using glm::vec3;

struct Light {
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct DirectionalLight {
    Light m_light;
    vec3 m_direction;
};

struct PointLight {
    Light light;
    vec3 position;
};

struct SpotLight {
    Light light;
    vec3 position;
    vec3 direction;
    vec2 borders;
};

}    // namespace owlet::light::phong
