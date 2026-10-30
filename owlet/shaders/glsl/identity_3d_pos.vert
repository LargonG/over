#version 330 core

#define POSITION_LOCATION 0
#define UV_LOCATION 1

uniform struct World {
    mat4 view;
    mat4 projection;
    mat4 view_projection;
} world;

uniform struct Object {
    mat4 model;
} obj;

// a_ == argument
layout (location = POSITION_LOCATION) in vec3 a_position;
layout (location = UV_LOCATION) in vec2 a_uv;

out vec2 o_uv;

void main() {
    gl_Position = world.view_projection * obj.model * vec4(a_position, 1.0);

    o_uv = a_uv;
}
