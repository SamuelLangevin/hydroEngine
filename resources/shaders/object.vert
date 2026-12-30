#version 430 core
layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec2 inTexCoords;

layout(std430, binding=1) buffer displacement{
    mat4 model[];
};

layout (std140) uniform Matrices{
    mat4 projection;
    mat4 view;
};

uniform int modelIndex;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

void main() {
    vec4 position = model[modelIndex] * vec4(inPosition, 1.0);
    FragPos = vec3(position);
    Normal = transpose(inverse(mat3(model[modelIndex]))) * inNormal;
    TexCoords = inTexCoords;
    gl_Position = projection * view * position;
}