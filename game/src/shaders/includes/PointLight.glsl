#ifndef POINTLIGHT_GLSL_
#define POINTLIGHT_GLSL_

#include "PBRLighting.glsl"

// positionWorldSpace is the world-space position of the shaded fragment
vec3 Lighting_PointLight(PointLight light, vec3 positionWorldSpace, vec3 albedo, vec3 N, float metallic, float roughness) {
    float range = light.PositionRange.a;
    vec3 lightPosition = light.PositionRange.xyz; // world-space light position
    vec3 color = light.ColorIntensity.rgb;
    float intensity = light.ColorIntensity.a;

    vec3 V = normalize(Scene.CameraPos.xyz - positionWorldSpace);
    vec3 L = normalize(lightPosition - positionWorldSpace);

    float dist = length(lightPosition - positionWorldSpace);
    float attenuation = clamp(1.0 - dist * dist / (range * range), 0.0, 1.0);

    return PBRLighting_LightContribution(V, L, N, albedo, metallic, roughness, color, intensity, attenuation);

}

#endif