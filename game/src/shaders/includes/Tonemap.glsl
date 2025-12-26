#ifndef TONEMAP_GLSL_
#define TONEMAP_GLSL_

vec3 GammaCorrect(vec3 color) {
    return pow(color, vec3(1.0/2.2));
}

vec3 TonemapReinhard(vec3 color) {
    return color / (color + vec3(1));
}

vec3 _TonemapUncharted2(vec3 x) {
    float A = 0.15;
    float B = 0.50;
    float C = 0.10;
    float D = 0.20;
    float E = 0.02;
    float F = 0.30;
    float W = 11.2;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}

vec3 TonemapUncharted2(vec3 color) {
    const float W = 11.2;
    float exposureBias = 2.0;
    vec3 curr = _TonemapUncharted2(exposureBias * color);
    vec3 whiteScale = 1.0 / _TonemapUncharted2(vec3(W));
    return curr * whiteScale;
}

vec3 TonemapHDR(vec3 x)
{
    vec3 a = 12.92 * x;
    vec3 b = 1.055 * pow(x, vec3(1.0 / 2.4)) - 0.055;
    return mix(b, a, lessThanEqual(x, vec3(0.0031308)));
}

#endif