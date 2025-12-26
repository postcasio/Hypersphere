#ifndef MOTION_VECTORS_GLSL_
#define MOTION_VECTORS_GLSL_

#include "Scene.glsl"

vec2 GetMotionVector() {
    vec2 currNdc = FragCurrClip.xy / max(FragCurrClip.w, 1e-6);
    vec2 prevNdc = FragPrevClip.xy / max(FragPrevClip.w, 1e-6);

    // Remove camera jitter so motion vectors represent true motion.
    // The renderer publishes the exact NDC jitter injected into the projection matrix.
    currNdc -= Scene.TaaJitterNdc.xy;
    prevNdc -= Scene.TaaJitterNdc.zw;

    vec2 ndcDelta = currNdc - prevNdc;
    // Stored motion is half NDC delta (convention used by the rest of the pipeline).
    return ndcDelta * 0.5;
}

#endif