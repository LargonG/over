#version 330 core

uniform struct Material {
    sampler2D tex;
} material;

in vec2 fin_uv;

out vec4 fout_color;

void main() {
    fout_color = texture(material.tex, fin_uv);
}
