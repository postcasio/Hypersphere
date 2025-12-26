#ifndef UNPACK_NORMAL_GLSL
#define UNPACK_NORMAL_GLSL

vec3 UnpackNormal(vec3 normal) {
    normal = normalize(normal * 2.0 - 1.0);
    return normalize(normal);
}

vec3 PackNormal(vec3 normal) {
    normal = normalize(normal);
    return normal * 0.5 + 0.5;
}

#endif