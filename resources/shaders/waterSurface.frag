#version 330 core
#include "pbr/pbrFunctions.glsl"

in vec3 FragPos;
in vec4 clipPosition;
in vec2 TexCoords;
in mat3 TBN;

uniform float time;
uniform vec3 viewPos;

uniform Material material;
uniform Environment environment;
uniform sampler2D noiseNormalMap;
uniform sampler2D depthMap;
uniform sampler2D solidObjectsTexture;
uniform vec2 windVelocity;

out vec4 FragColor;

// https://developer.nvidia.com/gpugems/gpugems/part-iii-materials/chapter-16-real-time-approximations-subsurface-scattering
float computeScatteringFactor(vec3 N, vec3 L){
    float wrap = 0.5;
    float scatterWidth = 2.0;
    float NdotL = dot(N, L);
    float NdotL_wrap = (NdotL + wrap) / (1 + wrap);
    float scatteringFactor = smoothstep(0.0, scatterWidth, NdotL_wrap) *
        smoothstep(scatterWidth * 2.0, scatterWidth, NdotL_wrap);
    return scatteringFactor;
}

/**
 * @param N normal of the fragment
 * @param V incoming direction of the camera's view
 * @returns the environment's contribution to the surface's color
 */
vec3 waterColor(vec3 N, vec3 V) {
    vec3 F_0 = mix(vec3(0.04), texture(material.texture_diffuse0, TexCoords).rgb, material.metallic);
    vec3 F = fresnelSchlickRoughness(max(dot(N, V), 0.0), F_0, material.roughness);
    vec3 kS = F; //Ratio of the light reflected
    vec3 kD = (1.0 - kS) * (1.0 - material.metallic); //Ratio of the light absorbed

    vec3 L = vec3(1.0, -1.0, 1.0);
    float scatteringFactor = computeScatteringFactor(N ,L);
    vec3 albedo = texture(material.texture_diffuse0, TexCoords).rgb;
    vec3 scatterColor = 20 * albedo *texture(environment.irradianceMap, -L).rgb;
    vec3 diffuseColor = albedo + scatteringFactor * scatterColor;
    vec3 diffuse = diffuseColor * texture(environment.irradianceMap, N).xyz;

    const float MAX_REFLECTION_LOD = 0.0;
    vec3 reflected = reflect(-V, N);
    vec3 prefilteredColor = textureLod(environment.prefilterMap, reflected, MAX_REFLECTION_LOD).rgb;
    vec2 envBRDF = texture(environment.brdfLUT, vec2(max(dot(N, V), 0.0), material.roughness)).rg;
    vec3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y);

    return (kD * diffuse + specular);
}

void main(){
    vec3 normal = normalize(texture(noiseNormalMap, TexCoords + windVelocity * time).rgb* 2.0 - 1.0);
    normal = mix(vec3(0.0, 0.0, 1.0), normal, length(windVelocity));

    vec3 N = TBN * normalize(normal);
    vec3 V = normalize(viewPos - FragPos);
    vec3 ambient = waterColor(N, V);

    vec3 color = ambient;
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0/2.2));
    FragColor = vec4(color, 1.0);




    vec3 ndc = clipPosition.xyz / clipPosition.w;
    vec2 screenTexCoords = ndc.xy * 0.5 + 0.5;
    float waterDepth = ndc.z * 0.5 + 0.5;

    vec2 distortionStrength = vec2(0.3, 0.3);
    vec2 distortion = vec2(normal.x, -normal.y) * distortionStrength;
    vec2 distortedUVs = screenTexCoords + distortion;

    float objectDepth = texture(depthMap, distortedUVs).r;
    //float distanceToObject = length(V)*objectDepth /waterDepth;
    //float distanceThroughWater = distanceToObject - length(V);
    //float blend = smoothstep(0, 0.1, distanceThroughWater);
    //distortedUVs = screenTexCoords + distortion * blend;
    //objectDepth = texture(depthMap, distortedUVs).r;

    if(objectDepth < 1.0){
        //FragColor = mix(FragColor, texture(solidObjectsTexture, distortedUVs), exp(-distanceThroughWater*2000));
        FragColor = mix(FragColor, texture(solidObjectsTexture, distortedUVs), 0.3);
    }
}