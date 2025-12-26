#version 450

#include "includes/Scene.glsl"
#include "includes/GlobalBindlessTextures.glsl"
#include "includes/UnpackNormal.glsl"

layout(location = 0) in vec2 InFragPos;
layout(location = 0) out vec4 OutColor;

// Tunable constants (can be promoted to uniforms later)
const int SAMPLE_COUNT = 64;
const float RADIUS = 0.5;        // world-space sampling radius
const float BIAS = 0.025;        // avoid self-occlusion
const float INTENSITY = 1;     // final AO multiplier

// simple smoothstep / falloff for sample contribution
float rangeAttenuation(float dist, float radius) {
    return smoothstep(0.0, 1.0, radius / dist);
}

void main() {
    vec2 texSize = getBindlessTextureSize(Scene.BindlessIndices.Position, 0);
    const vec2 NOISE_SCALE = vec2(texSize.x/4.0, texSize.y/4.0);   // tiling for rotation/noise texture
    // UV in [0,1]
    vec2 uv = InFragPos;

    vec3 worldPos = bindlessTexture(Scene.BindlessIndices.Position, uv).xyz;
    vec3 viewPos = (Scene.View * vec4(worldPos, 1.0)).xyz;

    // skip if no geometry
    if (length(worldPos) < 0.001) {
        OutColor = vec4(1.0);
        return;
    }

    vec3 worldNormal = bindlessTexture(Scene.BindlessIndices.Normal, uv).xyz; // already unpackedd

    // Random rotation vector from small noise texture to rotate the kernel per-pixel
    vec3 noise = bindlessTexture(Scene.BindlessIndices.SsaoNoise, uv * NOISE_SCALE).xyz * 2.0 - 1.0;

    // Create TBN matrix from normal and random tangent
    vec3 tangent = normalize(noise - worldNormal * dot(noise, worldNormal));
    vec3 bitangent = cross(worldNormal, tangent);
    mat3 TBN = mat3(tangent, bitangent, worldNormal);

    // Accumulate occlusion
    float ao = 0.0;

    for (int i = 0; i < SAMPLE_COUNT; ++i) {
        vec3 kernelSample = TBN * Scene.SsaoKernel[i].xyz;

        // sample in world space
        vec3 samplePos = worldPos + kernelSample * RADIUS;

        // project sample position to screen space
        vec3 sampleViewPos = (Scene.View * vec4(samplePos, 1.0)).xyz;
        vec4 offset = Scene.Projection * vec4(sampleViewPos, 1.0);
        offset.xyz /= offset.w;
        offset.xyz = offset.xyz * 0.5 + 0.5;// to [0,1] UV

        // skip samples outside the screen
        if (offset.x < 0.0 || offset.x > 1.0 || offset.y < 0.0 || offset.y > 1.0)
        continue;

        vec3 sampleWorldSpace = bindlessTexture(Scene.BindlessIndices.Position, offset.xy).xyz;
        vec3 sampleViewSpace = (Scene.View * vec4(sampleWorldSpace, 1.0)).xyz;

        float sampleDepthView = sampleViewSpace.z;
        float rangeCheck = rangeAttenuation(length(sampleViewSpace - viewPos), RADIUS / abs(sampleViewPos.z - sampleDepthView));

        // Accumulate occlusion if sample is occluded
        if (sampleDepthView >= sampleViewPos.z + BIAS) {
            ao += rangeCheck;
        }
    }

    // Normalize and output AO
    ao /= float(SAMPLE_COUNT);
    ao = 1.0 - clamp(ao * INTENSITY, 0.0, 1.0);

    // Output AO in RGB for compatibility with existing pipeline (can be changed to single channel RT)
    OutColor = vec4(vec3(ao), 1.0);
}
