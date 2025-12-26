#version 450

#include "includes/Scene.glsl"
#include "includes/PointLight.glsl"
#include "includes/DirectionalLight.glsl"
#include "includes/UnpackNormal.glsl"
#include "includes/GlobalBindlessTextures.glsl"
#include "includes/Tonemap.glsl"

layout(location = 0) in vec2 InFragPos;
layout(location = 0) out vec4 OutColor;

void main() {
    vec3 Lo = vec3(0, 0, 0);

    // G-buffer now stores world-space position and normal
    vec3 normal = normalize(bindlessTexture(Scene.BindlessIndices.Normal, InFragPos).xyz);
    vec3 position = bindlessTexture(Scene.BindlessIndices.Position, InFragPos).xyz;
    vec3 albedo = bindlessTexture(Scene.BindlessIndices.Albedo, InFragPos).xyz;
    vec3 orm = bindlessTexture(Scene.BindlessIndices.Orm, InFragPos).xyz;
    float ssao = bindlessTexture(Scene.BindlessIndices.SsaoBlur, InFragPos).x;

    float metallic = orm.z;
    float roughness = orm.y;

    for (int i = 0; i < Scene.PointLightCount; i++) {
        Lo += Lighting_PointLight(Scene.PointLights[i], position, albedo, normal, metallic, roughness);
    }

    for (int i = 0; i < Scene.DirectionalLightCount; i++) {
        Lo += Lighting_DirectionalLight(Scene.DirectionalLights[i], position, albedo, normal, metallic, roughness);
    }

    vec3 ambient;

    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    if (Scene.HasIrradianceMap == 1 && Scene.HasPrefilteredEnvironmentMap == 1) {
        vec3 V = normalize(Scene.CameraPos.xyz - position);
        vec3 R = reflect(-V, normal);

        const float MAX_REFLECTION_LOD = bindlessTextureCubeQueryLevels(Scene.BindlessIndices.PrefilteredEnvironmentMap) - 1;
        vec3 prefilteredColor = bindlessTextureCubeLod(Scene.BindlessIndices.PrefilteredEnvironmentMap, R, roughness * MAX_REFLECTION_LOD).rgb;

        vec3 F        = fresnelSchlickRoughness(max(dot(normal, V), 0.0), F0, roughness);
        vec2 envBRDF  = texture(InBrdfLut, vec2(max(dot(normal, V), 0.0), roughness)).rg;
        vec3 specular = prefilteredColor * (F * envBRDF.x + envBRDF.y);

        vec3 kS = F;
        vec3 kD = (1.0 - kS) * (1.0 - metallic);
        vec3 irradiance = bindlessTextureCube(Scene.BindlessIndices.IrradianceMap, normal).rgb;
        vec3 diffuse = irradiance * albedo;

        ambient = (kD * diffuse + specular) * orm.x;
    } else {
        ambient = vec3(0.25, 0.25, 0.25) * albedo * orm.x;
    }

    Lo += ambient * (Scene.RenderSettings.UseSsao == 1 ? (ssao): 1.0);

    Lo = clamp(Lo, 0.0, 100.0);

    OutColor = vec4(Lo, 1.0);
}
