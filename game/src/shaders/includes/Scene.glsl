#ifndef SCENE_GLSL
#define SCENE_GLSL

struct PointLight {
    vec4 PositionRange;
    vec4 ColorIntensity;
    int CastsShadows;
};

struct DirectionalLight {
    vec4 Direction;
    vec4 ColorIntensity;
    int CastsShadows;
};

struct PostProcess {
    float Exposure;
    float Bloom;
};

struct SceneBindlessIndices {
    int Albedo;
    int Position;
    int Normal;
    int Orm;
    int Depth;
    int MotionVectors;
    int Lighting;
    int Ssao;
    int SsaoNoise;
    int SsaoBlur;
    int EnvironmentMap;
    int IrradianceMap;
    int PrefilteredEnvironmentMap;
    int BloomOutput;
    int TaaOutput;
    int FinalOutput;
};

struct RenderSettings {
    int UseSsao;
    int UseHdr;
    float Exposure;
};

layout(std140, set = 1, binding = 0) uniform SceneUniform {
    mat4 Projection;
    mat4 View;
    mat4 PrevProjection;
    mat4 PrevView;
    vec4 CameraPos;
    float NearPlane;
    float FarPlane;
    float Time;
    int PointLightCount;
    int DirectionalLightCount;
    // Temporal AA jitter in pixels: xy = current frame jitter, zw = previous frame jitter.
    vec4 TaaJitterPx;
    // Temporal AA jitter in NDC: xy = current frame jitter, zw = previous frame jitter.
    vec4 TaaJitterNdc;
    // Temporal AA: single previous resolved frame.
    int TaaHasHistory;
    int TaaHistoryIndex;
    PointLight PointLights[16];
    DirectionalLight DirectionalLights[4];
    int HasEnvironmentMap;
    int HasIrradianceMap;
    int HasPrefilteredEnvironmentMap;
    vec4 SsaoKernel[64];
    SceneBindlessIndices BindlessIndices;
    RenderSettings RenderSettings;
} Scene;

layout(set = 1, binding = 1) uniform sampler2D InBrdfLut;

#endif