//https://learnopengl.com/Guest-Articles/2021/Tessellation/Tessellation

#version 430 core
#include "waveFunctions.glsl"

layout (quads, fractional_odd_spacing, ccw) in;
in vec2 TextureCoord[];

layout (std140) uniform Matrices{
    mat4 projection;
    mat4 view;
};

uniform mat4 model;
uniform float time;

out vec3 FragPos;
out vec2 TexCoords;
out vec4 clipPosition;
out mat3 TBN;

void main() {
    float u = gl_TessCoord.x;
    float v = gl_TessCoord.y;

    vec2 t00 = TextureCoord[0];
    vec2 t01 = TextureCoord[1];
    vec2 t10 = TextureCoord[2];
    vec2 t11 = TextureCoord[3];

    vec2 t0 = (t01 - t00) * u + t00;
    vec2 t1 = (t11 - t10) * u + t10;
    int TEXTURE_UNDERSCALING = 40;
    TexCoords = TEXTURE_UNDERSCALING * ((t1 - t0) * v + t0);

    vec4 p00 = gl_in[0].gl_Position;
    vec4 p01 = gl_in[1].gl_Position;
    vec4 p10 = gl_in[2].gl_Position;
    vec4 p11 = gl_in[3].gl_Position;

    vec4 uVec = p01 - p00;
    vec4 vVec = p10 - p00;
    vec4 normal = normalize(vec4(cross(vVec.xyz, uVec.xyz), 0));

    vec4 p0 = (p01 - p00) * u + p00;
    vec4 p1 = (p11 - p10) * u + p10;
    vec4 xzPos = (p1 - p0) * v + p0;
    vec4 basePos = model * xzPos;

    vec3 T = computeWavesTangent(basePos.xyz, time);
    vec3 B = computeWavesBinormal(basePos.xyz, time);
    vec3 N = cross(T, B);
    TBN = mat3(T, B, N);

    vec4 displacedPos = vec4(computeWavesDisplacement(basePos.xyz, time), 1.0);
    gl_Position = projection * view * displacedPos;
    clipPosition = gl_Position;
    FragPos = vec3(displacedPos);
}
