#ifndef NOISE_GLSL_
#define NOISE_GLSL_

// Simple, dependency-free noise helpers.
// All functions are deterministic and continuous.
//
// Provided API (all return float in [0,1] unless noted):
//   float hs_hash11(float p);
//   float hs_hash12(vec2 p);
//   float hs_hash13(vec3 p);
//
//   float hs_valueNoise1D(float x);
//   float hs_valueNoise2D(vec2 p);
//   float hs_valueNoise3D(vec3 p);
//
//   float hs_perlinNoise2D(vec2 p); // [-1,1]
//   float hs_perlinNoise3D(vec3 p); // [-1,1]

float hs_hash11(float p) {
    // Dave Hoskins-style hash (compact, fast).
    p = fract(p * 0.1031);
    p *= p + 33.33;
    p *= p + p;
    return fract(p);
}

float hs_hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float hs_hash13(vec3 p3) {
    p3 = fract(p3 * 0.1031);
    p3 += dot(p3, p3.zyx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float hs_fade(float t) {
    // Quintic smoothing (Perlin's fade).
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

float hs_lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

float hs_valueNoise1D(float x) {
    float i = floor(x);
    float f = fract(x);
    float u = hs_fade(f);

    float a = hs_hash11(i);
    float b = hs_hash11(i + 1.0);

    return hs_lerp(a, b, u);
}

float hs_valueNoise2D(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = vec2(hs_fade(f.x), hs_fade(f.y));

    float a = hs_hash12(i + vec2(0.0, 0.0));
    float b = hs_hash12(i + vec2(1.0, 0.0));
    float c = hs_hash12(i + vec2(0.0, 1.0));
    float d = hs_hash12(i + vec2(1.0, 1.0));

    float x1 = hs_lerp(a, b, u.x);
    float x2 = hs_lerp(c, d, u.x);
    return hs_lerp(x1, x2, u.y);
}

float hs_valueNoise3D(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    vec3 u = vec3(hs_fade(f.x), hs_fade(f.y), hs_fade(f.z));

    float a = hs_hash13(i + vec3(0, 0, 0));
    float b = hs_hash13(i + vec3(1, 0, 0));
    float c = hs_hash13(i + vec3(0, 1, 0));
    float d = hs_hash13(i + vec3(1, 1, 0));
    float e = hs_hash13(i + vec3(0, 0, 1));
    float f1 = hs_hash13(i + vec3(1, 0, 1));
    float g = hs_hash13(i + vec3(0, 1, 1));
    float h = hs_hash13(i + vec3(1, 1, 1));

    float x1 = hs_lerp(a, b, u.x);
    float x2 = hs_lerp(c, d, u.x);
    float x3 = hs_lerp(e, f1, u.x);
    float x4 = hs_lerp(g, h, u.x);

    float y1 = hs_lerp(x1, x2, u.y);
    float y2 = hs_lerp(x3, x4, u.y);

    return hs_lerp(y1, y2, u.z);
}

vec2 hs_grad2(vec2 p) {
    // Random unit-ish gradient
    float a = hs_hash12(p) * 6.28318530718;
    return vec2(cos(a), sin(a));
}

vec3 hs_grad3(vec3 p) {
    // Random point on sphere-ish.
    float u = hs_hash13(p);
    float v = hs_hash13(p + 17.0);
    float a = 6.28318530718 * u;
    float z = v * 2.0 - 1.0;
    float r = sqrt(max(0.0, 1.0 - z * z));
    return vec3(r * cos(a), r * sin(a), z);
}

float hs_perlinNoise2D(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);

    vec2 u = vec2(hs_fade(f.x), hs_fade(f.y));

    float n00 = dot(hs_grad2(i + vec2(0.0, 0.0)), f - vec2(0.0, 0.0));
    float n10 = dot(hs_grad2(i + vec2(1.0, 0.0)), f - vec2(1.0, 0.0));
    float n01 = dot(hs_grad2(i + vec2(0.0, 1.0)), f - vec2(0.0, 1.0));
    float n11 = dot(hs_grad2(i + vec2(1.0, 1.0)), f - vec2(1.0, 1.0));

    float x1 = hs_lerp(n00, n10, u.x);
    float x2 = hs_lerp(n01, n11, u.x);
    return hs_lerp(x1, x2, u.y);
}

float hs_perlinNoise3D(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    vec3 u = vec3(hs_fade(f.x), hs_fade(f.y), hs_fade(f.z));

    float n000 = dot(hs_grad3(i + vec3(0, 0, 0)), f - vec3(0, 0, 0));
    float n100 = dot(hs_grad3(i + vec3(1, 0, 0)), f - vec3(1, 0, 0));
    float n010 = dot(hs_grad3(i + vec3(0, 1, 0)), f - vec3(0, 1, 0));
    float n110 = dot(hs_grad3(i + vec3(1, 1, 0)), f - vec3(1, 1, 0));

    float n001 = dot(hs_grad3(i + vec3(0, 0, 1)), f - vec3(0, 0, 1));
    float n101 = dot(hs_grad3(i + vec3(1, 0, 1)), f - vec3(1, 0, 1));
    float n011 = dot(hs_grad3(i + vec3(0, 1, 1)), f - vec3(0, 1, 1));
    float n111 = dot(hs_grad3(i + vec3(1, 1, 1)), f - vec3(1, 1, 1));

    float x00 = hs_lerp(n000, n100, u.x);
    float x10 = hs_lerp(n010, n110, u.x);
    float x01 = hs_lerp(n001, n101, u.x);
    float x11 = hs_lerp(n011, n111, u.x);

    float y0 = hs_lerp(x00, x10, u.y);
    float y1 = hs_lerp(x01, x11, u.y);

    return hs_lerp(y0, y1, u.z);
}

#endif

