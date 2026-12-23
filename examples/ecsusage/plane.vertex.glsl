#version 450 core

/*
CHUNK_SIZE WILL BE 4x4,
so:
object = {
    unsigned char x:2;
    unsigned char y:2;
    unsigned char z:2;
}
*/

layout (std430, binding = 0) readonly buffer ChunkObjects {
    int objects[];
};

layout (location = 0) in vec2 a_Pos;

uniform mat4 u_Model;
uniform mat4 u_View;
uniform mat4 u_Projection;


void main() {
    int object = objects[gl_InstanceID];
    int x = (object) & 3;
    int y = (object >> 2) & 3;
    int z = (object >> 4) & 3 -2;
    vec3 v = vec3(x, y, z);
    gl_Position = u_Projection * u_View * u_Model * vec4(a_Pos + v.xy, v.z, 1.0);
}
