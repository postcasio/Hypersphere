import {Texture} from "../assets";
import {AssetID} from "../assets";
import {Color} from "../Color";
import {calculateMipLevels, UPDATE_COMBINED_IMAGE_SAMPLER} from "./utils";

export interface BloomPassInitializeOptions {
    /** Descriptor set layout containing the input sampler at binding 0. */
    inputSamplerDescriptorSetLayout: DescriptorSetLayout;
    /** Output format for bloom mip chain. Defaults to HDR format. */
    format?: ImageFormat;
    /** Max mip count (clamped to calculated mip levels). Defaults to 7 to mirror C++ pass. */
    maxMipCount?: number;
}

export interface BloomPassResizeOptions {
    extent: UVec2;
}

export interface BloomPassRunOptions {
    commandBuffer: CommandBuffer;

    /** Input sampler descriptor set (binding 0: combined image sampler). */
    inputSamplerDescriptorSet: DescriptorSet;

    /** Extent of the source image. Used to (re)create mip chain. */
    extent: UVec2;
}

export class BloomPass {
    samplerDescriptorSetLayout!: DescriptorSetLayout;
    sampler!: Sampler;

    pipelineLayout!: PipelineLayout;
    downPipeline!: DynamicGraphicsPipeline;
    upPipeline!: DynamicGraphicsPipeline;

    private format: ImageFormat = ImageFormat.eR16G16B16A16Sfloat;
    private maxMipCount: number = 7;

    private extent: UVec2 = new UVec2(1, 1);

    private mipTextures: Texture[] = [];
    private mipSamplerDescriptorSets: DescriptorSet[] = [];

    /** The final bloom texture after upsample (mip 0). */
    get output(): Texture | undefined {
        return this.mipTextures[0];
    }

    async initialize(options: BloomPassInitializeOptions) {
        this.format = options.format ?? ImageFormat.eR16G16B16A16Sfloat;
        this.maxMipCount = options.maxMipCount ?? 7;

        // A tiny one-binding layout holding the sampler for each mip.
        this.samplerDescriptorSetLayout = new DescriptorSetLayout({
            name: "BloomSamplers",
            bindings: [
                {
                    binding: 0,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: 1,
                    stageFlags: ShaderStage.eFragment
                }
            ]
        });

        this.sampler = new Sampler({
            name: "BloomSampler",
            magFilter: Filter.eLinear,
            minFilter: Filter.eLinear,
            mipmapMode: SamplerMipmapMode.eLinear,
            addressModeU: SamplerAddressMode.eClampToEdge,
            addressModeV: SamplerAddressMode.eClampToEdge,
            addressModeW: SamplerAddressMode.eClampToEdge,
        });

        this.pipelineLayout = new PipelineLayout({
            name: "BloomPipelineLayout",
            descriptorSetLayouts: [options.inputSamplerDescriptorSetLayout],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.downPipeline = new DynamicGraphicsPipeline({
            name: "BloomDownPipeline",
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
                        name: "BloomDownFragmentShader",
                        binary: await fs.readBinary("shaders/BloomDown.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: this.format,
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

        this.upPipeline = new DynamicGraphicsPipeline({
            name: "BloomUpPipeline",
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
                        name: "BloomUpFragmentShader",
                        binary: await fs.readBinary("shaders/BloomUp.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: this.format,
                    blend: {
                        blendEnable: true,
                        srcColorBlendFactor: BlendFactor.eOne,
                        dstColorBlendFactor: BlendFactor.eOne,
                        colorBlendOp: BlendOp.eAdd,
                        srcAlphaBlendFactor: BlendFactor.eOne,
                        dstAlphaBlendFactor: BlendFactor.eOne,
                        alphaBlendOp: BlendOp.eAdd,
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

    setExtent(options: BloomPassResizeOptions) {
        if (options.extent.x === this.extent.x && options.extent.y === this.extent.y) return;
        this.extent = new UVec2(options.extent);

        this.updateRenderTargets();
    }

    private updateRenderTargets() {
        this.mipTextures = [];
        this.mipSamplerDescriptorSets = [];

        const mipCount = calculateMipLevels(this.extent);

        for (let i = 0; i < mipCount; i++) {
            const w = Math.max(this.extent.x >> i, 1);
            const h = Math.max(this.extent.y >> i, 1);

            const tex = new Texture({
                name: `BloomMip_${i}`,
                id: AssetID.Null,
                extent: new UVec2(w, h),
                format: this.format,
                mipLevels: 1,
                sampler: {
                    // We bind our own sampler objects via descriptor sets below, but this keeps
                    // the Texture API happy and mirrors sampling behaviour for UI/debug.
                    addressModeU: SamplerAddressMode.eClampToEdge,
                    addressModeV: SamplerAddressMode.eClampToEdge,
                    addressModeW: SamplerAddressMode.eClampToEdge,
                    magFilter: Filter.eLinear,
                    minFilter: Filter.eLinear,
                    mipmapMode: SamplerMipmapMode.eLinear
                }
            });

            this.mipTextures.push(tex);

            const set = new DescriptorSet({
                name: `BloomSampler_${i}`,
                layout: this.samplerDescriptorSetLayout
            });

            set.update([
                UPDATE_COMBINED_IMAGE_SAMPLER(0, tex, this.sampler)
            ]);

            this.mipSamplerDescriptorSets.push(set);
        }
    }

    run(options: BloomPassRunOptions) {
        // Make sure our mip chain matches the current source extent.
        this.setExtent({extent: options.extent});

        const cmd = options.commandBuffer;

        // Downsample
        for (let i = 0; i < this.mipTextures.length; i++) {
            const target = this.mipTextures[i]!;
            const extent = new UVec2(target.image.extent);

            cmd.pipelineBarrier({
                image: target.image,
                newLayout: ImageLayout.eColorAttachmentOptimal
            });

            cmd.setViewport(IVec2.ZERO, extent);
            cmd.setScissor(IVec2.ZERO, extent);

            cmd.beginRendering({
                offset: IVec2.ZERO,
                extent,
                colorAttachments: [
                    {
                        imageView: target.imageView,
                        loadOp: AttachmentLoadOp.eClear,
                        storeOp: AttachmentStoreOp.eStore,
                        clearColor: Color.BLACK
                    }
                ]
            });

            cmd.bindDynamicPipeline(this.downPipeline);

            if (i === 0) {
                cmd.bindDescriptorSets({
                    descriptorSets: [options.inputSamplerDescriptorSet],
                    firstSet: 0,
                    bindPoint: PipelineBindPoint.eGraphics
                });
            } else {
                cmd.bindDescriptorSets({
                    descriptorSets: [this.mipSamplerDescriptorSets[i - 1]!],
                    firstSet: 0,
                    bindPoint: PipelineBindPoint.eGraphics
                });
            }

            cmd.drawFullscreenTriangle();
            cmd.endRendering();

            cmd.pipelineBarrier({
                image: target.image,
                newLayout: ImageLayout.eShaderReadOnlyOptimal
            });
        }

        // Upsample (additive)
        for (let i = this.mipTextures.length - 1; i > 0; i--) {
            const target = this.mipTextures[i - 1]!;
            const extent = new UVec2(target.image.extent);

            cmd.pipelineBarrier({
                image: target.image,
                newLayout: ImageLayout.eColorAttachmentOptimal
            });

            cmd.setViewport(IVec2.ZERO, extent);
            cmd.setScissor(IVec2.ZERO, extent);

            cmd.beginRendering({
                offset: IVec2.ZERO,
                extent,
                colorAttachments: [
                    {
                        imageView: target.imageView,
                        loadOp: AttachmentLoadOp.eLoad,
                        storeOp: AttachmentStoreOp.eStore,
                        clearColor: Color.BLACK
                    }
                ]
            });

            cmd.bindDynamicPipeline(this.upPipeline);
            cmd.bindDescriptorSets({
                descriptorSets: [this.mipSamplerDescriptorSets[i]!],
                firstSet: 0,
                bindPoint: PipelineBindPoint.eGraphics
            });

            cmd.drawFullscreenTriangle();
            cmd.endRendering();

            cmd.pipelineBarrier({
                image: target.image,
                newLayout: ImageLayout.eShaderReadOnlyOptimal
            });
        }
        //
        // // Optional: composite to a target texture in-place by running the up pipeline once more.
        // // This closely matches typical pipelines where bloom is added onto the main lighting output.
        // if (options.compositeTarget && this.mipTextures.length > 0) {
        //     const bloomTex = this.mipTextures[0]!;
        //     const out = options.compositeTarget;
        //     const extent = new UVec2(out.image.extent);
        //
        //     if (extent.x === 0 || extent.y === 0) return;
        //
        //     cmd.pipelineBarrier({
        //         image: out.image,
        //         newLayout: ImageLayout.eColorAttachmentOptimal
        //     });
        //
        //     cmd.setViewport(IVec2.ZERO, extent);
        //     cmd.setScissor(IVec2.ZERO, extent);
        //
        //     cmd.beginRendering({
        //         offset: IVec2.ZERO,
        //         extent,
        //         colorAttachments: [
        //             {
        //                 imageView: out.imageView,
        //                 loadOp: AttachmentLoadOp.eLoad,
        //                 storeOp: AttachmentStoreOp.eStore,
        //                 clearColor: Color.BLACK
        //             }
        //         ]
        //     });
        //
        //     cmd.bindDynamicPipeline(this.upPipeline);
        //
        //     // Temporary descriptor set using the same one-binding layout; avoids needing bindless.
        //     const compositeSet = new DescriptorSet({
        //         name: "BloomCompositeSampler",
        //         layout: this.samplerDescriptorSetLayout
        //     });
        //
        //     compositeSet.update([
        //         {
        //             binding: 0,
        //             type: DescriptorType.eCombinedImageSampler,
        //             data: [
        //                 {
        //                     imageView: bloomTex.imageView,
        //                     sampler: this.sampler
        //                 }
        //             ]
        //         }
        //     ]);
        //
        //     cmd.bindDescriptorSets({
        //         descriptorSets: [compositeSet],
        //         firstSet: 0,
        //         bindPoint: PipelineBindPoint.eGraphics
        //     });
        //
        //     cmd.drawFullscreenTriangle();
        //     cmd.endRendering();
        //
        //     cmd.pipelineBarrier({
        //         image: out.image,
        //         newLayout: ImageLayout.eShaderReadOnlyOptimal
        //     });
        // }
    }
}

