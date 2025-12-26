#version 450

#include "includes/GlobalBindlessTextures.glsl"
#include "includes/Scene.glsl"
#include "includes/Tonemap.glsl"

layout(location = 0) in vec3 InFragPos;

layout(location = 0) out vec4 OutColor;

void main() {
    vec3 envColor = vec3(0, 0, 0);

    if (Scene.HasEnvironmentMap == 1) {
        envColor = bindlessTextureCubeLod(Scene.BindlessIndices.EnvironmentMap, InFragPos, 0).rgb;
    }

    OutColor = vec4(envColor, 1);
}