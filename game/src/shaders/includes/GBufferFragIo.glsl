#ifndef GBUFFER_FRAG_IO_GLSL_
#define GBUFFER_FRAG_IO_GLSL_

// NOTE: FragPos and FragNormal are now in WORLD SPACE (previously were written in view space)
layout(location = 0) in vec3 FragPos; // world-space position
layout(location = 1) in vec2 FragTexCoord;
layout(location = 2) in vec3 FragNormal; // world-space normal
layout(location = 3) in mat3 FragTBN; // tangent->world matrix
layout(location = 6) in vec4 FragCurrClip;
layout(location = 7) in vec4 FragPrevClip;

layout(location = 0) out vec4 OutAlbedo;
layout(location = 1) out vec4 OutPosition; // stores world-space position.xyz
layout(location = 2) out vec4 OutNormal;   // stores world-space normal.xyz (and potentially packed normal)
layout(location = 3) out vec4 OutOrm;
layout(location = 4) out vec4 OutMotion;

#endif