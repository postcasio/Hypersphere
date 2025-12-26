#version 450

#include "includes/Scene.glsl"
#include "includes/GlobalBindlessTextures.glsl"

layout(location = 0) in vec2 InFragPos;
layout(location = 0) out vec4 OutColor;

void main() {
    vec2 texSize = getBindlessTextureSize(Scene.BindlessIndices.Ssao, 0);
    vec2 uv = InFragPos;

    vec2 texelSize = 1.0 / texSize;

    // Simple 3x3 box blur on SSAO texture
    float ao = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            vec2 offset = uv + vec2(x, y) * texelSize;
            ao += bindlessTexture(Scene.BindlessIndices.Ssao, offset).x;
        }
    }

    ao /= 9.0;
    ao = clamp(ao, 0.0, 1.0);

    OutColor = vec4(vec3(ao), 1.0);
}

