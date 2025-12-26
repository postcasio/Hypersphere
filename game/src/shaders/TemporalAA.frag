#version 450

layout(location = 0) in vec2 InFragPos;
layout(location = 0) out vec4 OutColor;

#include "includes/Scene.glsl"
#include "includes/GlobalBindlessTextures.glsl"

// Basic TAA (inspired by https://alextardif.com/TAA.html):
// - current color: Scene.BindlessIndices.FinalOutput
// - history color: Scene.TaaHistoryIndex (previous resolved frame)
// - reprojection: screen-space via motion vectors written in gbuffer
// - stabilization: neighborhood clip + adaptive history weight

// The following code is licensed under the MIT license: https://gist.github.com/TheRealMJP/bc503b0b87b643d3505d41eab8b332ae

// Samples a texture with Catmull-Rom filtering, using 9 texture fetches instead of 16.
// Ported from HLSL to GLSL and adapted to use the engine's bindless texture sampling.
// See http://vec3.ca/bicubic-filtering-in-fewer-taps/ for more details
vec4 sampleTextureCatmullRom(uint texIndex, vec2 uv, vec2 texSize)
{
    // Clamp the base uv so our 4x4 neighborhood can't run away at screen edges
    // even if the sampler state isn't clamp-to-edge.
    vec2 texel = 1.0 / max(texSize, vec2(1.0));
    uv = clamp(uv, texel * 0.5, vec2(1.0) - texel * 0.5);

    // Sample a 4x4 neighborhood around uv. texPos1 is the center of the [1,1] texel in the 4x4 grid.
    vec2 samplePos = uv * texSize;
    vec2 texPos1 = floor(samplePos - 0.5) + 0.5;

    // Fractional position within the texel.
    vec2 f = samplePos - texPos1;

    // Pre-expanded Catmull-Rom weights.
    vec2 w0 = f * (-0.5 + f * (1.0 - 0.5 * f));
    vec2 w1 = 1.0 + f * f * (-2.5 + 1.5 * f);
    vec2 w2 = f * (0.5 + f * (2.0 - 1.5 * f));
    vec2 w3 = f * f * (-0.5 + 0.5 * f);

    // Combine middle weights so we can emulate the original 9-tap approach.
    vec2 w12 = w1 + w2;
    // Avoid NaNs if w12 is extremely small.
    vec2 offset12 = w2 / max(w12, vec2(1e-6));

    // Final UVs in texel space.
    vec2 texPos0 = texPos1 - 1.0;
    vec2 texPos3 = texPos1 + 2.0;
    vec2 texPos12 = texPos1 + offset12;

    vec2 uv0 = texPos0 / texSize;
    vec2 uv3 = texPos3 / texSize;
    vec2 uv12 = texPos12 / texSize;

    // Clamp taps as well (important near borders)
    uv0 = clamp(uv0, vec2(0.0), vec2(1.0));
    uv3 = clamp(uv3, vec2(0.0), vec2(1.0));
    uv12 = clamp(uv12, vec2(0.0), vec2(1.0));

    vec4 result = vec4(0.0);

    result += bindlessTexture(texIndex, vec2(uv0.x, uv0.y)) * (w0.x * w0.y);
    result += bindlessTexture(texIndex, vec2(uv12.x, uv0.y)) * (w12.x * w0.y);
    result += bindlessTexture(texIndex, vec2(uv3.x, uv0.y)) * (w3.x * w0.y);

    result += bindlessTexture(texIndex, vec2(uv0.x, uv12.y)) * (w0.x * w12.y);
    result += bindlessTexture(texIndex, vec2(uv12.x, uv12.y)) * (w12.x * w12.y);
    result += bindlessTexture(texIndex, vec2(uv3.x, uv12.y)) * (w3.x * w12.y);

    result += bindlessTexture(texIndex, vec2(uv0.x, uv3.y)) * (w0.x * w3.y);
    result += bindlessTexture(texIndex, vec2(uv12.x, uv3.y)) * (w12.x * w3.y);
    result += bindlessTexture(texIndex, vec2(uv3.x, uv3.y)) * (w3.x * w3.y);

    return result;
}

float luminance(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

// YCoCg helpers (better behaved than RGB for clipping)
vec3 RGBToYCoCg(vec3 c) {
    float Y  = dot(c, vec3(0.25, 0.50, 0.25));
    float Co = dot(c, vec3(0.50, 0.00, -0.50));
    float Cg = dot(c, vec3(-0.25, 0.50, -0.25));
    return vec3(Y, Co, Cg);
}

vec3 YCoCgToRGB(vec3 c) {
    float Y  = c.x;
    float Co = c.y;
    float Cg = c.z;

    float r = Y + Co - Cg;
    float g = Y + Cg;
    float b = Y - Co - Cg;
    return vec3(r, g, b);
}

// Clip point p to an axis-aligned bounding box defined by [mn, mx].
// This is the same result as clamp for an AABB, but we keep it as a dedicated function
// since TAA writeups often refer to it explicitly as "clip".
vec3 clipAabb(vec3 mn, vec3 mx, vec3 p) {
    return clamp(p, mn, mx);
}

void main() {
    vec2 uv = InFragPos;

    vec2 texSize = getBindlessTextureSize(Scene.BindlessIndices.FinalOutput, 0);
    vec2 texel = 1.0 / max(texSize, vec2(1.0));

    vec3 curr = bindlessTexture(uint(Scene.BindlessIndices.FinalOutput), uv).rgb;

    // Single-frame history.
    if (Scene.TaaHasHistory == 0 || Scene.TaaHistoryIndex < 0) {
        OutColor = vec4(curr, 1.0);
        return;
    }

    // MotionVectors.glsl stores: motion = (currNdc - prevNdc) * 0.5, with jitter removed.
    // Convert to UV-space delta:
    //  - NDC->UV scale: uv = ndc * 0.5 + 0.5  =>  uvDelta = ndcDelta * 0.5
    //  - stored motion is half-NDC delta      =>  ndcDelta = motion * 2
    //  => uvDelta = motion
    // Vulkan mapping flips Y between NDC (+Y up) and UV (+Y down), so flip Y.
    vec2 motionHalfNdc = bindlessTexture(Scene.BindlessIndices.MotionVectors, uv).rg;
    vec2 velocityUv = vec2(motionHalfNdc.x, -motionHalfNdc.y);

    // We'll compute history UV from the closest-depth (foreground) sample in the neighborhood.
    // This tends to reduce disocclusion smearing when a thin foreground object moves across background.
    vec2 prevUv = uv - velocityUv;

    // Accumulate neighborhood bounds in YCoCg directly (RGB bounds don't map to YCoCg bounds).
    vec3 neighborhoodMinYcc = vec3( 1e20);
    vec3 neighborhoodMaxYcc = vec3(-1e20);

    vec3 sourceSampleTotal = vec3(0.0);
    float sourceSampleWeight = 0.0;

    // Convert uv -> pixel coords for clamped neighborhood fetches.
    ivec2 sourceDimensions = ivec2(texSize);
    ivec2 basePixelPosition = ivec2(clamp(floor(uv * texSize), vec2(0.0), texSize - vec2(1.0)));

    // Pick the nearest depth sample in the 3x3 neighborhood.
    // Using reversed-Z (near=1, far=0) for better precision, so we look for the largest depth value.
    float closestDepth = 0.0;
    ivec2 closestDepthPixelPosition = basePixelPosition;

    // Stable 3x3 weighting.
    // Using Mitchell here requires fractional offsets; since this loop samples pixel centers, a Gaussian is more appropriate.
    const float w1 = 0.36787944117; // exp(-1)
    const float w2 = 0.13533528324; // exp(-2)

    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            int d2 = x * x + y * y;
            float subSampleWeight = (d2 == 0) ? 1.0 : ((d2 == 1) ? w1 : w2);

            ivec2 pixelPosition = basePixelPosition + ivec2(x, y);
            pixelPosition = clamp(pixelPosition, ivec2(0), sourceDimensions - ivec2(1));

            // Fetch neighbor at pixel center.
            vec2 u = (vec2(pixelPosition) + 0.5) / texSize;

            // "neighbor = max(0, SourceColor[...])". Keeps neighborhood bounds sane under undershoot.
            vec3 neighbor = max(vec3(0.0), bindlessTexture(uint(Scene.BindlessIndices.FinalOutput), u).rgb);

            sourceSampleTotal += neighbor * subSampleWeight;
            sourceSampleWeight += subSampleWeight;

            vec3 neighborYcc = RGBToYCoCg(neighbor);
            neighborhoodMinYcc = min(neighborhoodMinYcc, neighborYcc);
            neighborhoodMaxYcc = max(neighborhoodMaxYcc, neighborYcc);

            float currentDepth = bindlessTexture(Scene.BindlessIndices.Depth, u).r;
            if (currentDepth > closestDepth) {
                closestDepth = currentDepth;
                closestDepthPixelPosition = pixelPosition;
            }
        }
    }

    vec3 neighborhoodAvg = (abs(sourceSampleWeight) > 1e-6) ? (sourceSampleTotal / sourceSampleWeight) : curr;

    // Reproject using velocity at the closest-depth pixel.
    // This is a cheap approximation of "velocity from foreground".
    vec2 closestUv = (vec2(closestDepthPixelPosition) + 0.5) / texSize;
    vec2 closestMotionHalfNdc = bindlessTexture(Scene.BindlessIndices.MotionVectors, closestUv).rg;
    vec2 closestVelocityUv = vec2(closestMotionHalfNdc.x, -closestMotionHalfNdc.y);
    prevUv = closestUv - closestVelocityUv;

    // If reprojection lands outside screen, fall back to current.
    if (any(lessThan(prevUv, vec2(0.0))) || any(greaterThan(prevUv, vec2(1.0)))) {
        OutColor = vec4(curr, 1.0);
        return;
    }

    // History sample (Catmull-Rom)
    vec3 histRgb = sampleTextureCatmullRom(uint(Scene.TaaHistoryIndex), prevUv, texSize).rgb;

    // Compute history luminance BEFORE clipping for proper disocclusion detection
    float histL = luminance(histRgb);

    // Depth-based disocclusion detection: compare current depth at closest pixel with reprojected history depth
    // This helps detect when reprojection samples from a different surface (e.g., background revealed by moving foreground)
    float histDepth = bindlessTexture(Scene.BindlessIndices.Depth, prevUv).r;
    float depthDiff = abs(closestDepth - histDepth);
    // In reversed-Z, small depth differences matter more at near plane (depth ~1.0)
    // Use relative threshold that scales with depth
    float depthThreshold = 0.01 * (1.0 + closestDepth);
    float depthConfidence = 1.0 - clamp(depthDiff / depthThreshold, 0.0, 1.0);

    // Clip history into current neighborhood bounds (in YCoCg).
    vec3 histYcc = RGBToYCoCg(histRgb);
    histYcc = clipAabb(neighborhoodMinYcc, neighborhoodMaxYcc, histYcc);
    histRgb = YCoCgToRGB(histYcc);

    // --- Confidence / blend ---
    // Motion confidence: interpret motion in pixels for a more stable threshold.
    float velPixels = length(closestVelocityUv * texSize);
    float motionConfidence = 1.0 - clamp(velPixels / 32.0, 0.0, 1.0);

    float currL = max(luminance(curr), 1e-5);
    float lumaDiff = abs(histL - currL) / currL;
    float lumaConfidence = 1.0 - clamp(lumaDiff * 2.0, 0.0, 1.0);

    // Base alpha is the maximum history contribution.
    // Use high history weight for stability but ensure minimum current frame contribution
    float baseAlpha = 0.95;
    float minAlpha = 0.2; // Minimum history weight to prevent complete ghosting

    // Combined confidence gates history usage: motion, luma, and depth all affect trust in history
    float confidence = motionConfidence * lumaConfidence * depthConfidence;

    float alpha = clamp(baseAlpha * confidence, minAlpha, baseAlpha);

    // Bias toward neighborhood average when confidence is low to reduce flickering.
    // Use more aggressive blending (up to 70%) when confidence is very low.
    float stabilizeStrength = clamp(1.0 - confidence, 0.0, 1.0);
    vec3 currStable = mix(curr, neighborhoodAvg, 0.7 * stabilizeStrength);

    vec3 outColor = mix(currStable, histRgb, alpha);
    OutColor = vec4(outColor, 1.0);
}
