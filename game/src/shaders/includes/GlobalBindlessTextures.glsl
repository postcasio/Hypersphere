#ifndef GLOBAL_BINDLESS_TEXTURES_GLSL_
#define GLOBAL_BINDLESS_TEXTURES_GLSL_

#extension GL_EXT_nonuniform_qualifier : require

layout(set = 0, binding = 0) uniform sampler2D InBindless2D[];
layout(set = 0, binding = 1) uniform samplerCube InBindlessCube[];

vec4 bindlessTexture(uint index, vec2 uv)
{
    return texture(InBindless2D[nonuniformEXT(index)], uv);
//        return texture(InBindless2D[index], uv);
}

vec4 bindlessTextureCube(uint index, vec3 direction)
{
    return texture(InBindlessCube[nonuniformEXT(index)], direction);
        return texture(InBindlessCube[index], direction);
}

vec2 getBindlessTextureSize(uint index, int lod)
{
    return textureSize(InBindless2D[nonuniformEXT(index)], lod);
}

vec4 bindlessTextureLod(uint index, vec2 uv, float lod)
{
    return textureLod(InBindless2D[nonuniformEXT(index)], uv, lod);
}

vec4 bindlessTextureCubeLod(uint index, vec3 direction, float lod)
{
    return textureLod(InBindlessCube[nonuniformEXT(index)], direction, lod);
}

int bindlessTextureQueryLevels(uint index)
{
    return textureQueryLevels(InBindless2D[nonuniformEXT(index)]);
}

int bindlessTextureCubeQueryLevels(uint index)
{
    return textureQueryLevels(InBindlessCube[nonuniformEXT(index)]);
}

#endif