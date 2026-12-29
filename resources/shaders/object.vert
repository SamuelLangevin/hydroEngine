#version 430 core
layout (location = 0) in vec3 inPosition;
layout (location = 1) in vec3 inNormal;
layout (location = 2) in vec2 inTexCoords;

layout(std430, binding=1) buffer displacement{
    mat4 displacementMatrix[];
};

layout (std140) uniform Matrices{
    mat4 projection;
    mat4 view;
};

uniform mat4 model;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

void main() {
    vec4 position = displacementMatrix[0] * model * vec4(inPosition, 1.0);
    FragPos = vec3(position);
    Normal = transpose(inverse(mat3(displacementMatrix[0] * model))) * inNormal;
    TexCoords = inTexCoords;
    gl_Position = projection * view * position;
}