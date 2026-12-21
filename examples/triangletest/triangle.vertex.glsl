#version 330 core
layout (location = 0) in vec3 a_Pos;
layout (location = 1) in vec2 a_TexCoord;
layout (location = 2) in vec3 a_Color;

uniform mat4 u_Model;
uniform mat4 u_View;
uniform mat4 u_Projection;

out vec2 TexCoord;
out vec3 v_Color;

void main() {
    v_Color = a_Color;
    gl_Position = u_Projection * u_View * u_Model * vec4(a_Pos, 1.0);
    TexCoord = a_TexCoord;
}
