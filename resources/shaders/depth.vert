#version 430 core

layout (location = 0) in vec3 aPos;
layout(std430, binding=1) buffer displacement{
    mat4 model[];
};

layout (std140) uniform Matrices{
    mat4 projection;
    mat4 view;
};

uniform int modelIndex;

void main() {
    gl_Position = projection * view * model[modelIndex] * vec4(aPos, 1.0);
}