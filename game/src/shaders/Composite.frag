#version 450

layout(location = 0) in vec2 InFragPos;
layout(location = 0) out vec4 OutColor;

#include "includes/Scene.glsl"
#include "includes/Tonemap.glsl"
#include "includes/GlobalBindlessTextures.glsl"

void main() {
    vec3 lighting = bindlessTexture(Scene.BindlessIndices.Lighting, InFragPos).rgb;
    vec3 bloom = bindlessTexture(Scene.BindlessIndices.BloomOutput, InFragPos).rgb;

    vec3 color = (lighting + bloom * 0.05) * Scene.RenderSettings.Exposure;

    if (Scene.RenderSettings.UseHdr == 1) {
        OutColor = vec4(color, 1.0);
    }
    else {
        OutColor = vec4(GammaCorrect(TonemapReinhard(color)), 1.0);
    }
}
