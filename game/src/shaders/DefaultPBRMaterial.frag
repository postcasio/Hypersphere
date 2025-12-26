#version 450

#include "includes/Scene.glsl"
#include "includes/GBufferFragIo.glsl"
#include "includes/UnpackNormal.glsl"
#include "includes/MotionVectors.glsl"

void main() {


    vec3 orm = vec3(1, 0.5, 0);
    vec3 sampledNormal = vec3(0.0, 0.0, 1);
    vec3 worldNormal = normalize(FragTBN * sampledNormal);
    // remap worldNormal from [-1, 1] to [0, 1]
    vec3 mappedNormal = worldNormal * 0.5 + 0.5;
//    vec3 mappedLocalNormal = sampledNormal * 0.5 + 0.5;
    vec3 albedo = vec3(0.9, 0.95, 1.0);
//    vec3 albedo = vec3(1.0, 1.0, 1.0);
    OutAlbedo = vec4(albedo, 1.0);
    OutPosition = vec4(FragPos, 1.0); // world-space position
    OutNormal = vec4(worldNormal, 1.0);

    OutOrm = vec4(orm, 1.0);
    OutMotion = vec4(GetMotionVector(), 0.0, 1.0);
}