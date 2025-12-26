import {AssetID, Texture} from "../assets";
import {GeometryBufferPass} from "./GeometryBufferPass";
import {LightingPass} from "./LightingPass";
import {arrayOf, f32, i32, type Infer, mat4, struct, type StructInstance, vec4} from "../StructDesc";
import type {Camera} from "../world/Camera";
import type {World} from "../world/World";
import {PointLightComponent} from "../components/PointLight";
import {TransformComponent} from "../components/Transform";
import {DirectionalLightComponent} from "../components/DirectionalLight";
import {game} from "../main";
import {EnvironmentPass} from "./EnvironmentPass";
import {EnvironmentComponent} from "../components/Environment";
import type {BindlessTexture} from "./BindlessTextureSet";
import {SsaoPass} from "./SsaoPass";
import {PerFrameResource} from "./PerFrameResource";
import type {ConstructorType} from "../types";
import {UPDATE_COMBINED_IMAGE_SAMPLER, UPDATE_UNIFORM_BUFFER} from "./utils";
import {BloomPass} from "./BloomPass";
import {CompositePass} from "./CompositePass";
import {TemporalAAPass} from "./TemporalAAPass";
import {MaterialGraph} from "../editor/subeditors/materials/node-graph/MaterialGraph";


const vec4tmp = new Vec4();

const PointLightDesc = struct({
    PositionRange: vec4(),
    ColorIntensity: vec4(),
    CastsShadows: i32()
});

MaterialGraph.structRegistry.register({
    id: new AssetID('307e7b3b-79d1-4e4c-aa75-6d8eb1cefd7d'),
    name: 'Point Light',
    description: 'Point light source',
    glslName: 'PointLight',
})(PointLightDesc);

const DirectionalLightDesc = struct({
    Direction: vec4(),
    ColorIntensity: vec4(),
    CastsShadows: i32()
});

MaterialGraph.structRegistry.register({
    id: new AssetID('1ba86b6b-8a34-4f1c-b44b-ea4fd9416eb5'),
    name: 'Directional Light',
    description: 'Directional light source',
    glslName: 'DirectionalLight',
})(DirectionalLightDesc);

const BindlessIndicesDesc = struct({
    Albedo: i32(),
    Position: i32(),
    Normal: i32(),
    Orm: i32(),
    Depth: i32(),
    MotionVectors: i32(),
    LightingOutput: i32(),
    Ssao: i32(),
    SsaoNoise: i32(),
    SsaoBlur: i32(),
    EnvironmentMap: i32(),
    IrradianceMap: i32(),
    PrefilteredEnvironmentMap: i32(),
    BloomOutput: i32(),
    TaaOutput: i32(),
    FinalOutput: i32()
});

const RenderSettingsDesc = struct({
    UseSsao: i32(),
    UseHdr: i32(),
    Exposure: f32()
});

MaterialGraph.structRegistry.register({
    id: new AssetID('760bec3d-11d3-41b1-bc76-cbe26c17b61e'),
    name: 'Render Settings',
    description: 'General rendering settings',
    glslName: 'RenderSettings',
})(RenderSettingsDesc);

// Remove multi-frame history scaffolding.
// const TAA_HISTORY_MAX = 8;
export const SceneBufferDesc = struct({
    Projection: mat4(),
    CameraView: mat4(),
    PrevProjection: mat4(),
    PrevCameraView: mat4(),
    CameraPosition: vec4(),
    Near: f32(),
    Far: f32(),
    Time: f32(),
    PointLightCount: i32(),
    DirectionalLightCount: i32(),
    // Temporal AA jitter (in pixels). xy = current frame jitter, zw = previous frame jitter.
    // Shaders (motion vectors / TAA resolve) can use this to account for camera jitter.
    TaaJitterPx: vec4(),
    // Temporal AA jitter in NDC. xy = current frame jitter, zw = previous frame jitter.
    // This matches the clip-space offsets applied to the projection matrix (proj[8], proj[9]).
    TaaJitterNdc: vec4(),
    // Temporal AA: single previous resolved frame.
    // - taaHasHistory is 0 on first frame / after resets.
    // - taaHistoryIndex is the bindless texture index of the previous resolved frame (or -1).
    TaaHasHistory: i32(),
    TaaHistoryIndex: i32(),
    PointLights: arrayOf(PointLightDesc, 16),
    DirectionalLights: arrayOf(DirectionalLightDesc, 4),
    HasEnvironmentMap: i32(),
    HasIrradianceMap: i32(),
    HasPrefilteredEnvironmentMap: i32(),
    SsaoKernel: arrayOf(vec4(), 64),
    BindlessIndices: BindlessIndicesDesc,
    RenderSettings: RenderSettingsDesc,
});

MaterialGraph.structRegistry.register({
    id: new AssetID('45fa7ae4-819b-44fd-8d19-cbc139c41a47'),
    name: 'Scene Uniform',
    description: 'Scene renderer uniform buffer structure.',
    glslName: 'SceneUniform',
})(SceneBufferDesc);

export type SceneBuffer = StructInstance<Infer<typeof SceneBufferDesc>>;

export interface SceneRendererRenderSettings {
    useSsao: boolean;
    useHdr: boolean;
    exposure?: number;
}

export interface SceneRendererRunOptions {
    world: World;
    camera: Camera;
    cameraPosition: Vec3;
    cameraView: Mat4;
    commandBuffer: CommandBuffer;
    renderSettings: SceneRendererRenderSettings;
}

interface SceneRendererInitializeOptions {
    extent: UVec2;
    format?: ImageFormat;
    mipLevels?: number;
}

export class SceneRenderer {
    extent: UVec2 = new UVec2();
    mipLevels: number = 1;
    startTime: number = Date.now();

    // How strong the TAA jitter is, in "pixel" units where 1.0 == 1 pixel.
    // A full ±0.5px jitter can be very noticeable; 0.25px is a calmer default.
    taaJitterStrengthPx: number = 1.0;

    // Track jitter in pixels for current/previous frame so motion vectors can remove jitter.
    private currTaaJitterPx: { x: number; y: number } = {x: 0, y: 0};
    private prevTaaJitterPx: { x: number; y: number } = {x: 0, y: 0};

    // Configurable TAA history frames (bindless textures). Shaders access indices via SceneBuffer.
    // This is scaffolding only; an actual TAA pass can start consuming these indices later.
    // taaHistoryFrameCount: number = 4;
    // private taaHistoryTextures: BindlessTexture[] = [];

    // Single-frame TAA history (previous resolved frame).
    private taaHasHistory: boolean = false;

    taaHistoryTexture!: BindlessTexture;
    albedoTexture!: BindlessTexture;
    positionTexture!: BindlessTexture;
    normalTexture!: BindlessTexture;
    ormTexture!: BindlessTexture;
    depthTexture!: BindlessTexture;
    motionVectorsTexture!: BindlessTexture;
    lightingOutputTexture!: BindlessTexture;
    // TAA pass output for current frame (before it gets copied into the history ring).
    taaOutputTexture!: BindlessTexture;
    finalOutputTexture!: BindlessTexture;
    bloomOutputTexture!: BindlessTexture;
    ssaoTexture!: BindlessTexture;
    ssaoBlurTexture!: BindlessTexture;

    geometryBufferPass: GeometryBufferPass = new GeometryBufferPass();
    lightingPass: LightingPass = new LightingPass();
    environmentPass: EnvironmentPass = new EnvironmentPass();
    ssaoPass: SsaoPass = new SsaoPass();
    bloomPass: BloomPass = new BloomPass();
    compositePass: CompositePass = new CompositePass();
    temporalAaPass: TemporalAAPass = new TemporalAAPass();

    sceneBuffer: SceneBuffer = SceneBufferDesc.create();
    sceneGpuBuffer!: PerFrameResource<ConstructorType<Buffer>>;
    sceneDescriptorSet!: PerFrameResource<ConstructorType<DescriptorSet>>;

    // Lighting+bloom sampler set (separate from scene globals)
    // (Composite now samples via global bindless textures, so no sampler descriptor set needed here.)
    // static compositeSamplerDescriptorSetLayout: DescriptorSetLayout;
    // compositeSamplerDescriptorSet!: PerFrameResource<ConstructorType<DescriptorSet>>;

    // Bloom input sampler set (binding 0 = lighting). Bloom shouldn't reuse the composite sampler set.
    static bloomInputSamplerDescriptorSetLayout: DescriptorSetLayout;
    bloomInputSamplerDescriptorSet!: DescriptorSet;

    brdfLut!: Texture;

    outputFormat: ImageFormat = ImageFormat.eR16G16B16A16Sfloat;

    static sceneDescriptorSetLayout: DescriptorSetLayout;

    dispose() {

        this.taaHistoryTexture.dispose();
        this.albedoTexture.dispose();
        this.positionTexture.dispose();
        this.normalTexture.dispose();
        this.ormTexture.dispose();
        this.depthTexture.dispose();
        this.motionVectorsTexture.dispose();
        this.lightingOutputTexture.dispose();
        this.taaOutputTexture.dispose();
        this.finalOutputTexture.dispose();
        this.bloomOutputTexture.dispose();
        this.ssaoTexture.dispose();
        this.ssaoBlurTexture.dispose();
        this.ssaoPass.dispose();
    }

    static async initialize() {
        SceneRenderer.sceneDescriptorSetLayout = new DescriptorSetLayout({
            name: 'SceneDescriptorSetLayout',
            bindings: [
                {
                    binding: 0,
                      descriptorType: DescriptorType.eUniformBuffer,
                    descriptorCount: 1,
                    stageFlags: ShaderStage.eFragment | ShaderStage.eVertex
                },
                {
                    // BRDF LUT
                    binding: 1,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: 1,
                    stageFlags: ShaderStage.eFragment
                }
            ],
        });

        SceneRenderer.bloomInputSamplerDescriptorSetLayout = new DescriptorSetLayout({
            name: 'BloomInputSamplerDescriptorSetLayout',
            bindings: [
                {
                    // Lighting output input for bloom
                    binding: 0,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: 1,
                    stageFlags: ShaderStage.eFragment
                }
            ],
        });
    }

    async initialize(options: SceneRendererInitializeOptions) {
        this.extent.set(options.extent);

        this.outputFormat = options.format ?? ImageFormat.eR16G16B16A16Sfloat;
        this.mipLevels = options.mipLevels ?? 1;

        // Default history state.
        this.sceneBuffer.TaaHasHistory = 0;
        this.sceneBuffer.TaaHistoryIndex = -1;

        this.sceneGpuBuffer = new PerFrameResource({
            resource: Buffer,
            resourceOptions: {
                name: 'SceneBuffer',
                size: this.sceneBuffer.buffer.byteLength,
                usage: BufferUsageFlags.eUniformBuffer | BufferUsageFlags.eTransferDst
            }
        });

        this.sceneDescriptorSet = new PerFrameResource({
            resource: DescriptorSet,
            resourceOptions: {
                name: 'SceneDescriptorSet',
                layout: SceneRenderer.sceneDescriptorSetLayout
            }
        });

        // Composite now uses global bindless; no per-frame sampler DS.

        this.bloomInputSamplerDescriptorSet = new DescriptorSet({
            name: 'BloomInputSamplerDescriptorSet',
            layout: SceneRenderer.bloomInputSamplerDescriptorSetLayout
        });

        this.brdfLut = await Texture.createFromFile({
            name: 'BRDF_LUT',
            id: new AssetID(),
            path: 'assets/BRDF_LUT.exr',
            format: ImageFormat.eR32G32B32A32Sfloat,
            mipLevels: 1
        });

        await this.bloomPass.initialize({
            inputSamplerDescriptorSetLayout: SceneRenderer.bloomInputSamplerDescriptorSetLayout,
            format: this.outputFormat,
        });

        this.updateRenderTargets();

        await this.geometryBufferPass.initialize();

        // Initialize SSAO pass now that the gbuffer and SSAO targets exist.
        await this.ssaoPass.initialize({
            sceneDescriptorSetLayout: SceneRenderer.sceneDescriptorSetLayout,
            globalBindlessDescriptorSetLayout: game.renderContext.globalBindlessDescriptorSetLayout,
            targetFormat: this.ssaoTexture.texture.asset!.image.format,
            blurTargetFormat: this.ssaoBlurTexture.texture.asset!.image.format
        });

        // Initialize lighting pass now that descriptor set layouts exist in this renderer
        await this.lightingPass.initialize({
            sceneDescriptorSetLayout: SceneRenderer.sceneDescriptorSetLayout,
            globalBindlessDescriptorSetLayout: game.renderContext.globalBindlessDescriptorSetLayout,
            format: this.outputFormat
        });

        await this.environmentPass.initialize({
            sceneDescriptorSetLayout: SceneRenderer.sceneDescriptorSetLayout,
            globalBindlessDescriptorSetLayout: game.renderContext.globalBindlessDescriptorSetLayout,
            targetFormat: this.lightingOutputTexture.texture.asset!.image.format,
            targetDepthFormat: this.depthTexture.texture.asset!.image.format
        });

        await this.compositePass.initialize({
            globalBindlessDescriptorSetLayout: game.renderContext.globalBindlessDescriptorSetLayout,
            sceneDescriptorSetLayout: SceneRenderer.sceneDescriptorSetLayout,
            format: this.outputFormat,
        });

        await this.temporalAaPass.initialize({
            globalBindlessDescriptorSetLayout: game.renderContext.globalBindlessDescriptorSetLayout,
            sceneDescriptorSetLayout: SceneRenderer.sceneDescriptorSetLayout,
            format: this.outputFormat,
        });


        // Copy SSAO kernel (vec4 array) from SsaoPass into the scene uniform buffer.
        // This could be done each frame if the kernel is dynamic, but for now it's static.

        const kernelFloats = this.ssaoPass.kernel;

        for (let i = 0; i < kernelFloats.length / 4; i++) {
            const off = i * 4;
            vec4tmp.set(
                kernelFloats[off] ?? 0.0,
                kernelFloats[off + 1] ?? 0.0,
                kernelFloats[off + 2] ?? 0.0,
                kernelFloats[off + 3] ?? 0.0
            );
            this.sceneBuffer.SsaoKernel[i] = vec4tmp;
        }
    }

    updateRenderTargets() {
        const {extent} = this;
        const bindlessSet = game.renderContext.globalSamplers;

        this.taaHistoryTexture = bindlessSet.replaceTexture(this.taaHistoryTexture, new Texture({
            name: `TAAHistory`,
            id: AssetID.Null,
            extent,
            format: this.outputFormat
        }).createRef());

        // Any reallocation/resolution change invalidates history.
        this.taaHasHistory = false;

        this.albedoTexture = bindlessSet.replaceTexture(this.albedoTexture, new Texture({
            name: 'Albedo',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        }).createRef());

        this.positionTexture = bindlessSet.replaceTexture(this.positionTexture, new Texture({
            name: 'Position',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        }).createRef());

        this.normalTexture = bindlessSet.replaceTexture(this.normalTexture, new Texture({
            name: 'Normal',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        }).createRef());

        this.ormTexture = bindlessSet.replaceTexture(this.ormTexture, new Texture({
            name: 'ORM',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR8G8B8A8Unorm
        }).createRef());

        this.depthTexture = bindlessSet.replaceTexture(this.depthTexture, new Texture({
            name: 'Depth',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eD32Sfloat
        }).createRef());

        this.motionVectorsTexture = bindlessSet.replaceTexture(this.motionVectorsTexture, new Texture({
            name: 'MotionVectors',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        }).createRef());

        this.lightingOutputTexture = bindlessSet.replaceTexture(this.lightingOutputTexture, new Texture({
            name: 'LightingOutput',
            id: AssetID.Null,
            extent,
            format: this.outputFormat
        }).createRef());

        this.taaOutputTexture = bindlessSet.replaceTexture(this.taaOutputTexture, new Texture({
            name: 'TAAOutput',
            id: AssetID.Null,
            extent,
            format: this.outputFormat
        }).createRef());

        this.finalOutputTexture = bindlessSet.replaceTexture(this.finalOutputTexture, new Texture({
            name: 'FinalOutput',
            id: AssetID.Null,
            extent,
            format: this.outputFormat,
            mipLevels: this.mipLevels
        }).createRef());

        // Keep a stable bindless slot for bloom output. We will point it at BloomPass.output each frame.
        // Initialize to a valid texture so descriptor updates and debug views never hit null.
        this.bloomOutputTexture = bindlessSet.replaceTexture(this.bloomOutputTexture, new Texture({
            name: 'BloomOutput',
            id: AssetID.Null,
            extent,
            format: this.outputFormat
        }).createRef());

        this.ssaoTexture = bindlessSet.replaceTexture(this.ssaoTexture, new Texture({
            name: 'SSAO',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        }).createRef());

        this.ssaoBlurTexture = bindlessSet.replaceTexture(this.ssaoBlurTexture, new Texture({
            name: 'SSAOBlur',
            id: AssetID.Null,
            extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        }).createRef());

        this.sceneDescriptorSet.forEach((ds, i) => {
            ds.update([
                UPDATE_UNIFORM_BUFFER(0, this.sceneGpuBuffer.get(i)),
                UPDATE_COMBINED_IMAGE_SAMPLER(1, this.brdfLut)
            ]);
        });

        // Bloom input sampler: binding 0 = lighting (keep valid textures)
        this.bloomInputSamplerDescriptorSet.update([
            UPDATE_COMBINED_IMAGE_SAMPLER(0, this.lightingOutputTexture.texture.asset!),
        ]);


        // Composite uses bindless, so no sampler descriptor set updates.
    }

    private prevCameraView: Mat4 = new Mat4(1.0);
    private prevProjection: Mat4 = new Mat4(1.0);
    private hasPrevCamera: boolean = false;

    // Jittered projection used for the current frame.
    private jitteredProjection: Mat4 = new Mat4(1.0);

    // --- TAA jitter sequence state ---
    private taaJitterPhase: number = 0;

    private static halton(index: number, base: number): number {
        let f = 1.0;
        let r = 0.0;
        let i = index;
        while (i > 0) {
            f /= base;
            r += f * (i % base);
            i = Math.floor(i / base);
        }
        return r;
    }

    private getNextTaaJitterPx(): { x: number; y: number } {
        // Halton in [0,1). Center to [-0.5, 0.5) for sub-pixel jitter.
        // Start at 1 to avoid 0,0 on the first jittered frame after reset.
        const idx = (this.taaJitterPhase % 1024) + 1;
        const jx = (SceneRenderer.halton(idx, 2) - 0.5) * this.taaJitterStrengthPx;
        const jy = (SceneRenderer.halton(idx, 3) - 0.5) * this.taaJitterStrengthPx;
        this.taaJitterPhase++;
        return {x: jx, y: jy};
    }

    /**
     * Call this on camera cuts / camera switches so motion vectors don't streak across the screen.
     */
    invalidatePreviousCamera() {
        this.hasPrevCamera = false;
        // A camera cut invalidates temporal feedback.
        this.taaHasHistory = false;
        // Reset jitter sequence to reduce visible popping after cuts.
        this.taaJitterPhase = 0;
        // Reset jitter history so shaders don't see a large step.
        this.currTaaJitterPx = {x: 0, y: 0};
        this.prevTaaJitterPx = {x: 0, y: 0};
    }

    run(options: SceneRendererRunOptions) {
        // Build a jittered projection matrix (TAA) without mutating the Camera.
        this.jitteredProjection.set(options.camera.projection);

        // Preserve previous jitter before generating current jitter.
        this.prevTaaJitterPx = this.currTaaJitterPx;
        this.currTaaJitterPx = {x: 0, y: 0};

        if (this.extent.x > 0 && this.extent.y > 0) {
            const {x, y} = this.getNextTaaJitterPx();
            this.currTaaJitterPx = {x, y};

            const ox = (2.0 * x) / this.extent.x;
            const oy = (2.0 * y) / this.extent.y;

            const proj = this.jitteredProjection.toArray();
            // gl-matrix style: projection[8], projection[9] are the clip-space offsets.
            proj[2]! += ox;
            proj[6]! += oy;
            this.jitteredProjection.set(proj);
        }

        // Publish jitter into the scene uniform buffer.
        vec4tmp.set(this.currTaaJitterPx.x, this.currTaaJitterPx.y, this.prevTaaJitterPx.x, this.prevTaaJitterPx.y);
        this.sceneBuffer.TaaJitterPx = vec4tmp;

        const currJitterNdcX = (2.0 * this.currTaaJitterPx.x) / Math.max(1, this.extent.x);
        const currJitterNdcY = (2.0 * this.currTaaJitterPx.y) / Math.max(1, this.extent.y);
        const prevJitterNdcX = (2.0 * this.prevTaaJitterPx.x) / Math.max(1, this.extent.x);
        const prevJitterNdcY = (2.0 * this.prevTaaJitterPx.y) / Math.max(1, this.extent.y);
        vec4tmp.set(currJitterNdcX, currJitterNdcY, prevJitterNdcX, prevJitterNdcY);
        this.sceneBuffer.TaaJitterNdc = vec4tmp;

        // TAA history: single previous resolved frame.
        this.sceneBuffer.TaaHasHistory = this.taaHasHistory && this.taaHistoryTexture ? 1 : 0;
        this.sceneBuffer.TaaHistoryIndex = this.taaHasHistory && this.taaHistoryTexture ? this.taaHistoryTexture.index : -1;

        vec4tmp.set(options.cameraPosition, 0.0);
        this.sceneBuffer.CameraPosition = vec4tmp;
        this.sceneBuffer.Near = options.camera.nearPlane;
        this.sceneBuffer.Far = options.camera.farPlane;
        this.sceneBuffer.Time = (Date.now() - this.startTime) / 1000.0;

        // Current camera matrices
        this.sceneBuffer.Projection = this.jitteredProjection;
        this.sceneBuffer.CameraView = options.cameraView;

        // Previous camera matrices (default to current for first frame or after invalidation)
        if (this.hasPrevCamera) {
            this.sceneBuffer.PrevProjection = this.prevProjection;
            this.sceneBuffer.PrevCameraView = this.prevCameraView;
        } else {
            this.sceneBuffer.PrevProjection = this.jitteredProjection;
            this.sceneBuffer.PrevCameraView = options.cameraView;
            // Also initialize stored previous values so next frame's "hasPrevCamera" path is correct.
            this.prevProjection.set(this.jitteredProjection);
            this.prevCameraView.set(options.cameraView);
            this.hasPrevCamera = true;
        }

        // Copy point lights from world into scene buffer
        const pointLightEntities = options.world.queryAll(PointLightComponent, TransformComponent);
        const maxPointLights = this.sceneBuffer.PointLights.length;
        let count = 0;
        for (const e of pointLightEntities) {
            if (count >= maxPointLights) break;
            const plc = options.world.getComponent(e, PointLightComponent)!;
            const tc = options.world.getComponent(e, TransformComponent)!;
            if (!plc || !tc) continue;
            // PositionRange
            vec4tmp.set(tc.position, plc.range);
            this.sceneBuffer.PointLights[count]!.PositionRange = vec4tmp;
            // ColorIntensity (reuse vec4tmp for efficiency)
            vec4tmp.set(plc.color, plc.intensity);
            this.sceneBuffer.PointLights[count]!.ColorIntensity = vec4tmp;
            this.sceneBuffer.PointLights[count]!.CastsShadows = plc.castsShadows ? 1 : 0;
            count++;
        }
        this.sceneBuffer.PointLightCount = count;

        // Copy directional lights from world into scene buffer
        const dirLightEntities = options.world.queryAll(DirectionalLightComponent);
        const maxDirLights = this.sceneBuffer.DirectionalLights.length;
        let dirCount = 0;
        for (const e of dirLightEntities) {
            if (dirCount >= maxDirLights) break;
            const dlc = options.world.getComponent(e, DirectionalLightComponent);
            if (!dlc) continue;
            // Direction (w = 0 indicates direction vector)
            vec4tmp.set(dlc.direction, 0.0);
            this.sceneBuffer.DirectionalLights[dirCount]!.Direction = vec4tmp;
            // ColorIntensity
            vec4tmp.set(dlc.color, dlc.intensity);
            this.sceneBuffer.DirectionalLights[dirCount]!.ColorIntensity = vec4tmp;
            this.sceneBuffer.DirectionalLights[dirCount]!.CastsShadows = dlc.castsShadows ? 1 : 0;
            dirCount++;
        }
        this.sceneBuffer.DirectionalLightCount = dirCount;

        // Set bindless indices
        this.sceneBuffer.BindlessIndices.Albedo = this.albedoTexture.index;
        this.sceneBuffer.BindlessIndices.Position = this.positionTexture.index;
        this.sceneBuffer.BindlessIndices.Normal = this.normalTexture.index;
        this.sceneBuffer.BindlessIndices.Orm = this.ormTexture.index;
        this.sceneBuffer.BindlessIndices.Depth = this.depthTexture.index;
        this.sceneBuffer.BindlessIndices.MotionVectors = this.motionVectorsTexture.index;
        this.sceneBuffer.BindlessIndices.LightingOutput = this.lightingOutputTexture.index;
        this.sceneBuffer.BindlessIndices.Ssao = this.ssaoTexture.index;
        this.sceneBuffer.BindlessIndices.SsaoNoise = this.ssaoPass.noiseTexture.index;
        this.sceneBuffer.BindlessIndices.SsaoBlur = this.ssaoBlurTexture.index;
        this.sceneBuffer.BindlessIndices.BloomOutput = this.bloomOutputTexture.index;
        this.sceneBuffer.BindlessIndices.TaaOutput = this.taaOutputTexture.index;
        this.sceneBuffer.BindlessIndices.FinalOutput = this.finalOutputTexture.index;

        // Set render settings
        this.sceneBuffer.RenderSettings.UseSsao = options.renderSettings.useSsao ? 1 : 0;
        this.sceneBuffer.RenderSettings.UseHdr = options.renderSettings.useHdr ? 1 : 0;
        this.sceneBuffer.RenderSettings.Exposure = options.renderSettings.exposure ?? 1.0;

        let environment: Texture | null = null;

        const environments = options.world.queryAll(EnvironmentComponent);

        if (environments.length > 0) {
            const ec = options.world.getComponent(environments[0]!, EnvironmentComponent)!;

            if (ec.environmentMap) {
                this.sceneBuffer.HasEnvironmentMap = 1;
                this.sceneBuffer.BindlessIndices.EnvironmentMap = ec.environmentMap.index;
                environment = ec.environmentMap.texture.asset!;
            } else {
                this.sceneBuffer.HasEnvironmentMap = 0;
                this.sceneBuffer.BindlessIndices.EnvironmentMap = -1;
            }

            if (ec.irradianceMap) {
                this.sceneBuffer.HasIrradianceMap = 1;
                this.sceneBuffer.BindlessIndices.IrradianceMap = ec.irradianceMap.index;
            } else {
                this.sceneBuffer.HasIrradianceMap = 0;
                this.sceneBuffer.BindlessIndices.IrradianceMap = -1;
            }

            if (ec.prefilteredEnvironmentMap) {
                this.sceneBuffer.HasPrefilteredEnvironmentMap = 1;
                this.sceneBuffer.BindlessIndices.PrefilteredEnvironmentMap = ec.prefilteredEnvironmentMap.index;
            } else {
                this.sceneBuffer.HasPrefilteredEnvironmentMap = 0;
                this.sceneBuffer.BindlessIndices.PrefilteredEnvironmentMap = -1;
            }
        } else {
            this.sceneBuffer.HasEnvironmentMap = 0;
            this.sceneBuffer.HasIrradianceMap = 0;
            this.sceneBuffer.HasPrefilteredEnvironmentMap = 0;
            this.sceneBuffer.BindlessIndices.EnvironmentMap = -1;
            this.sceneBuffer.BindlessIndices.IrradianceMap = -1;
            this.sceneBuffer.BindlessIndices.PrefilteredEnvironmentMap = -1;
        }

        this.sceneGpuBuffer.current().upload(this.sceneBuffer.buffer);

        this.geometryBufferPass.run({
            commandBuffer: options.commandBuffer,
            sceneDescriptorSet: this.sceneDescriptorSet.current(),
            globalBindlessDescriptorSet: game.renderContext.globalBindlessDescriptorSet,
            extent: this.extent,
            albedo: this.albedoTexture.texture.asset!,
            position: this.positionTexture.texture.asset!,
            normal: this.normalTexture.texture.asset!,
            orm: this.ormTexture.texture.asset!,
            depth: this.depthTexture.texture.asset!,
            motionVectors: this.motionVectorsTexture.texture.asset!,
            world: options.world,
            camera: options.camera
        });

        // SSAO + blur (now combined in SsaoPass)
        if (options.renderSettings.useSsao) {
            this.ssaoPass.run({
                commandBuffer: options.commandBuffer,
                sceneDescriptorSet: this.sceneDescriptorSet.current(),
                globalBindlessDescriptorSet: game.renderContext.globalBindlessDescriptorSet,
                ssaoOutput: this.ssaoTexture.texture.asset!,
                ssaoBlurOutput: this.ssaoBlurTexture.texture.asset!,
                extent: this.extent
            });
        }

        this.lightingPass.run({
            commandBuffer: options.commandBuffer,
            sceneDescriptorSet: this.sceneDescriptorSet.current(),
            globalBindlessDescriptorSet: game.renderContext.globalBindlessDescriptorSet,
            output: this.lightingOutputTexture.texture.asset!
        });


        if (environment) {
            this.environmentPass.run({
                commandBuffer: options.commandBuffer,
                sceneDescriptorSet: this.sceneDescriptorSet.current(),
                globalBindlessDescriptorSet: game.renderContext.globalBindlessDescriptorSet,
                output: this.lightingOutputTexture.texture.asset!,
                depthOutput: this.depthTexture.texture.asset!
            });
        }

        // Bloom (source = lighting output). If not used, composite pass will effectively be lighting only.
        // For now, run bloom unconditionally; you can gate this behind a render setting later.
        this.bloomPass.run({
            commandBuffer: options.commandBuffer,
            inputSamplerDescriptorSet: this.bloomInputSamplerDescriptorSet,
            extent: this.extent,
        });

        // Temporal AA: resolve lighting into taaOutputTexture (current resolved frame), then copy into the single history texture.
        if (this.taaHistoryTexture) {
            // Run TAA pass into the dedicated output target.
            this.temporalAaPass.run({
                commandBuffer: options.commandBuffer,
                globalBindlessDescriptorSet: game.renderContext.globalBindlessDescriptorSet,
                sceneDescriptorSet: this.sceneDescriptorSet.current(),
                output: this.taaOutputTexture.texture.asset!
            });

            // Copy TAA output into history.
            {
                const dst = this.taaHistoryTexture.texture.asset!;
                const src = this.taaOutputTexture.texture.asset!;

                options.commandBuffer.pipelineBarrier({
                    image: dst.image,
                    newLayout: ImageLayout.eTransferDstOptimal
                });
                options.commandBuffer.pipelineBarrier({
                    image: src.image,
                    newLayout: ImageLayout.eTransferSrcOptimal
                });

                options.commandBuffer.blitImage({
                    sourceImage: src.image,
                    destinationImage: dst.image,
                    sourceExtent: new IVec3(src.image.extent),
                    destinationExtent: new IVec3(dst.image.extent)
                });

                options.commandBuffer.pipelineBarrier({
                    image: dst.image,
                    newLayout: ImageLayout.eShaderReadOnlyOptimal
                });
                options.commandBuffer.pipelineBarrier({
                    image: src.image,
                    newLayout: ImageLayout.eShaderReadOnlyOptimal
                });
            }

            // Mark history valid for next frame.
            this.taaHasHistory = true;
        }

        // Composite TAA-resolved lighting + bloom into final output.
        this.compositePass.run({
            commandBuffer: options.commandBuffer,
            globalBindlessDescriptorSet: game.renderContext.globalBindlessDescriptorSet,
            sceneDescriptorSet: this.sceneDescriptorSet.current(),
            output: this.finalOutputTexture.texture.asset!
        });

        // Store for next frame
        this.prevProjection.set(this.jitteredProjection);
        this.prevCameraView.set(options.cameraView);
    }

    setExtent(extent: UVec2) {
        this.extent.set(extent);

        this.updateRenderTargets();

        this.bloomPass.setExtent({extent: this.extent});

        this.bloomOutputTexture = game.renderContext.globalSamplers.replaceTexture(this.bloomOutputTexture, this.bloomPass.output!.createRef());

        // Reset jitter when the resolution changes.
        this.taaJitterPhase = 0;
        this.currTaaJitterPx = {x: 0, y: 0};
        this.prevTaaJitterPx = {x: 0, y: 0};
    }

    getOutput() {
        return this.finalOutputTexture.texture;
    }

    getOutputBindless() {
        return this.finalOutputTexture;
    }
}

export type SceneRendererTarget = {
    [K in keyof SceneRenderer]: SceneRenderer[K] extends BindlessTexture ? K : never
}[keyof SceneRenderer];
