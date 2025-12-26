#ifndef DIRECTIONALLIGHT_GLSL
#define DIRECTIONALLIGHT_GLSL

#include "PBRLighting.glsl"

// positionWorldSpace is the world-space position of the shaded fragment
vec3 Lighting_DirectionalLight(DirectionalLight light, vec3 positionWorldSpace, vec3 albedo, vec3 N, float metallic, float roughness) {
    vec3 lightDirection = normalize(light.Direction.xyz); // assumed to be world-space direction
    vec3 color = light.ColorIntensity.rgb;
    float intensity = light.ColorIntensity.a;

    vec3 V = normalize(Scene.CameraPos.xyz - positionWorldSpace);
    vec3 L = normalize(-lightDirection);

    return PBRLighting_LightContribution(V, L, N, albedo, metallic, roughness, color, intensity, 1.0);

}

#endif