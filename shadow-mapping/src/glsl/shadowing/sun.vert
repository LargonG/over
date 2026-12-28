#version 330 core

uniform struct MVP {
    mat4 model;
    mat4 view;
    mat4  projection;
} u_mvp;

layout(location = 0) in vec3 a_position;

void main() {
    gl_Position = u_mvp.projection * u_mvp.view * u_mvp.model * vec4(a_position, 1.0);
}
