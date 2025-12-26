import {AssetID, Texture} from "../assets";
import {Color} from "../Color";
import {game} from "../main";
import type {BindlessTexture} from "./BindlessTextureSet";
import {lerp} from "../utils";

export interface SsaoPassInitializeOptions {
    sceneDescriptorSetLayout: DescriptorSetLayout;
    globalBindlessDescriptorSetLayout: DescriptorSetLayout;
    targetFormat: ImageFormat;
    // Optional format for the blurred SSAO output; if provided, the blur pipeline is created.
    blurTargetFormat?: ImageFormat;
}

export interface SsaoPassRunOptions {
    commandBuffer: CommandBuffer;
    sceneDescriptorSet: DescriptorSet;
    globalBindlessDescriptorSet: DescriptorSet;
    // Raw SSAO output target (was "output" before).
    ssaoOutput: Texture;
    // Optional blurred SSAO output target; if provided and blur pipeline exists, blur will be executed.
    ssaoBlurOutput?: Texture;
    // If explicitly false, skip blur even if ssaoBlurOutput is provided.
    performBlur?: boolean;
    extent?: UVec2;
}

const vec3tmp = new Vec3();

export class SsaoPass {
    // Main SSAO pipeline
    pipelineLayout!: PipelineLayout;
    pipeline!: DynamicGraphicsPipeline;

    // Optional blur pipeline (previously SsaoBlurPass)
    blurPipelineLayout?: PipelineLayout;
    blurPipeline?: DynamicGraphicsPipeline;

    // kernel stored on CPU and exposed so SceneRenderer can write it into the scene uniform buffer
    // 64 vec4s (vec4 count = 64, floats = 64 * 4)
    kernel: Float32Array = new Float32Array(64 * 4);

    noiseTexture!: BindlessTexture;

    dispose() {
        // Pipelines/layouts are GPU objects and should be cleaned up if they expose a dispose/destroy API.
        // The engine currently relies on GC for most pipeline objects, so we mirror that and do not
        // explicitly destroy them here to avoid diverging from other passes.
    }

    async initialize(options: SsaoPassInitializeOptions) {
        const bindlessSet = game.renderContext.globalSamplers;

        // generate hemisphere kernel (in tangent space z-up) and store in kernelBuffer as vec4s
        // we store 64 vec4 samples in the scene UBO; generate 64 samples here to match.
        const kernelCount = 64;
        for (let i = 0; i < kernelCount; i++) {
            // generate random direction in hemisphere
            vec3tmp.set(Math.random() * 2 - 1, Math.random() * 2 - 1, Math.random());
            vec3tmp.normalize();

            let scale = i / kernelCount;
            scale = lerp(0.1, 1.0, scale * scale);
            vec3tmp.multiply(scale);

            const off = i * 4;
            this.kernel[off] = vec3tmp.x;
            this.kernel[off + 1] = vec3tmp.y;
            this.kernel[off + 2] = vec3tmp.z;
            this.kernel[off + 3] = 0.0;
        }

        // create small float32 noise texture (4x4) with random rotations
        const noiseSize = 4;
        const noisePixels = new Float32Array(noiseSize * noiseSize * 4);

        for (let i = 0; i < noiseSize * noiseSize; i++) {
            noisePixels[i * 4] = Math.random() * 2 - 1;
            noisePixels[i * 4 + 1] = Math.random() * 2 - 1;
            noisePixels[i * 4 + 2] = 0.0;
            noisePixels[i * 4 + 3] = 0.0;
        }


        this.noiseTexture = bindlessSet.replaceTexture(this.noiseTexture, Texture.createFromBuffer({
            name: 'SsaoNoise',
            id: new AssetID(),
            data: noisePixels.buffer,
            extent: new UVec3(noiseSize, noiseSize, 1),
            format: ImageFormat.eR32G32B32A32Sfloat,
            sampler: {
                addressModeU: SamplerAddressMode.eRepeat,
                addressModeV: SamplerAddressMode.eRepeat,
                addressModeW: SamplerAddressMode.eRepeat,
                magFilter: Filter.eNearest,
                minFilter: Filter.eNearest
            }
        }).createRef());

        // Main SSAO pipeline layout
        this.pipelineLayout = new PipelineLayout({
            name: "SsaoPipelineLayout",
            descriptorSetLayouts: [options.globalBindlessDescriptorSetLayout, options.sceneDescriptorSetLayout],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "SsaoPipeline",
            pipelineLayout: this.pipelineLayout,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "FullscreenTriangleVertexShader",
                        binary: await fs.readBinary("shaders/FullscreenTriangle.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "SsaoFragmentShader",
                        binary: await fs.readBinary("shaders/Ssao.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: options.targetFormat,
                    blend: {
                        blendEnable: false,
                        colorWriteMask: ColorComponent.eR | ColorComponent.eG | ColorComponent.eB | ColorComponent.eA
                    }
                }
            ],
            polygonMode: PolygonMode.eFill,
            cullMode: CullMode.eNone,
            depthTestEnable: false,
            depthWriteEnable: false
        });

        // Optional blur pipeline mirrors previous SsaoBlurPass implementation
        if (options.blurTargetFormat !== undefined) {
            this.blurPipelineLayout = new PipelineLayout({
                name: "SsaoBlurPipelineLayout",
                descriptorSetLayouts: [options.globalBindlessDescriptorSetLayout, options.sceneDescriptorSetLayout],
                flags: PipelineLayoutCreateFlags.eNone
            });

            this.blurPipeline = new DynamicGraphicsPipeline({
                name: "SsaoBlurPipeline",
                pipelineLayout: this.blurPipelineLayout,
                shaderStages: [
                    {
                        stage: ShaderStage.eVertex,
                        module: new Shader({
                            name: "FullscreenTriangleVertexShader",
                            binary: await fs.readBinary("shaders/FullscreenTriangle.vert.spv"),
                            entryPoint: "main"
                        })
                    },
                    {
                        stage: ShaderStage.eFragment,
                        module: new Shader({
                            name: "SsaoBlurFragmentShader",
                            binary: await fs.readBinary("shaders/SsaoBlur.frag.spv"),
                            entryPoint: "main"
                        })
                    }
                ],
                colorAttachments: [
                    {
                        format: options.blurTargetFormat,
                        blend: {
                            blendEnable: false,
                            colorWriteMask: ColorComponent.eR | ColorComponent.eG | ColorComponent.eB | ColorComponent.eA
                        }
                    }
                ],
                polygonMode: PolygonMode.eFill,
                cullMode: CullMode.eNone,
                depthTestEnable: false,
                depthWriteEnable: false
            });
        }
    }

    run(options: SsaoPassRunOptions) {
        const cmd = options.commandBuffer;
        const ssaoTarget = options.ssaoOutput;
        const extent = options.extent ? new UVec2(options.extent) : new UVec2(ssaoTarget.image.extent);

        // --- SSAO pass (unchanged behaviour, just renamed target) ---
        cmd.pipelineBarrier({
            image: ssaoTarget.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });

        cmd.beginRendering({
            offset: IVec2.ZERO,
            extent,
            colorAttachments: [
                {
                    imageView: ssaoTarget.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.WHITE
                }
            ]
        });

        cmd.bindDynamicPipeline(this.pipeline);

        cmd.setViewport(IVec2.ZERO, extent);
        cmd.setScissor(IVec2.ZERO, extent);

        cmd.bindDescriptorSets({
            descriptorSets: [options.globalBindlessDescriptorSet, options.sceneDescriptorSet],
            firstSet: 0,
            bindPoint: PipelineBindPoint.eGraphics
        });

        cmd.drawFullscreenTriangle();
        cmd.endRendering();

        // Raw SSAO is sampled by blur and/or lighting; keep it in shader-read layout.
        cmd.pipelineBarrier({
            image: ssaoTarget.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });

        const shouldBlur = options.performBlur !== false && this.blurPipeline && options.ssaoBlurOutput;
        if (!shouldBlur) {
            return;
        }

        const blurTarget = options.ssaoBlurOutput!;
        const blurExtent = options.extent ? new UVec2(options.extent) : new UVec2(blurTarget.image.extent);

        // --- SSAO blur pass (was SsaoBlurPass.run) ---
        cmd.pipelineBarrier({
            image: ssaoTarget.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });

        cmd.pipelineBarrier({
            image: blurTarget.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });

        cmd.beginRendering({
            offset: IVec2.ZERO,
            extent: blurExtent,
            colorAttachments: [
                {
                    imageView: blurTarget.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.WHITE
                }
            ]
        });

        cmd.bindDynamicPipeline(this.blurPipeline!);
        cmd.setViewport(IVec2.ZERO, blurExtent);
        cmd.setScissor(IVec2.ZERO, blurExtent);

        cmd.bindDescriptorSets({
            descriptorSets: [options.globalBindlessDescriptorSet, options.sceneDescriptorSet],
            firstSet: 0,
            bindPoint: PipelineBindPoint.eGraphics
        });

        cmd.drawFullscreenTriangle();
        cmd.endRendering();

        cmd.pipelineBarrier({
            image: blurTarget.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
    }
}
