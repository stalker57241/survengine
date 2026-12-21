#version 330 core

in vec2 TexCoord;
in vec3 v_Color;
out vec4 FragColor;

uniform sampler2D u_Texture;

void main() {
    FragColor = texture(u_Texture, TexCoord) * vec4(v_Color, 1.0);
}
