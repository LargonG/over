#version 440 core

uniform vec3 u_light_position;
uniform float u_far_plane;

in vec4 fragment_position;

void main() {
    float light_distance = length(fragment_position.xyz - u_light_position) / u_far_plane;
    gl_FragDepth = light_distance;
}
