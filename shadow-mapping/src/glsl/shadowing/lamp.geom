#version 440 core

uniform mat4 u_shadow_matrices[6];

layout(triangles) in;
layout(triangle_strip, max_vertices=18) out;

out vec4 fragment_position;

void main() {
    for (int face = 0; face < 6; face++) {
        gl_Layer = face;
        for (int i = 0; i < 3; i++) {
           fragment_position = gl_in[i].gl_Position;
           gl_Position = u_shadow_matrices[face] * fragment_position;
           EmitVertex(); 
        }
        EndPrimitive();
    }
}
