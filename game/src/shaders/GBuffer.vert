#version 450

#include "includes/Scene.glsl"
#include "includes/Model.glsl"
#include "includes/GBufferVertIo.glsl"

void main() {
    // Current and previous positions in clip space
    FragCurrClip = Scene.Projection * Scene.View * Model.Transform * vec4(InPosition, 1.0);
    FragPrevClip = Scene.PrevProjection * Scene.PrevView * Model.PrevTransform * vec4(InPosition, 1.0);

    gl_Position = FragCurrClip;

    FragTexCoord = InTexCoord;

    // Write world-space position to the G-Buffer
    FragPos = vec3(Model.Transform * vec4(InPosition, 1.0));

    // Transform tangent-space basis into world space using the Model.Normal matrix
    vec3 tangent = normalize(InTangent);
    vec3 normal = normalize(InNormal);
    vec3 bitangent = normalize(InBitangent);

    // Model.Normal is expected to be the inverse-transpose or appropriate normal matrix
    FragTBN = mat3(Model.Normal) * mat3(tangent, bitangent, normal);

    // World-space normal
    FragNormal = normalize(vec3(Model.Normal * vec4(InNormal, 0.0)));
}