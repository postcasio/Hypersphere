import {Color} from "../Color";
import type {Texture} from "../assets";

export interface CompositePassInitializeOptions {
    /** Global bindless descriptor set layout (set 0). */
    globalBindlessDescriptorSetLayout: DescriptorSetLayout;

    /** Scene descriptor set layout (set 1). */
    sceneDescriptorSetLayout: DescriptorSetLayout;

    /** Output format for final composite (typically HDR, matches lighting output). */
    format: ImageFormat;
}

export interface CompositePassRunOptions {
    commandBuffer: CommandBuffer;

    /** Global bindless descriptor set (set 0). */
    globalBindlessDescriptorSet: DescriptorSet;

    /** Scene descriptor set (set 1). */
    sceneDescriptorSet: DescriptorSet;

    /** The output target to render into. */
    output: Texture;
}

export class CompositePass {
    pipelineLayout!: PipelineLayout;
    pipeline!: DynamicGraphicsPipeline;

    async initialize(options: CompositePassInitializeOptions) {
        this.pipelineLayout = new PipelineLayout({
            name: "CompositePipelineLayout",
            descriptorSetLayouts: [options.globalBindlessDescriptorSetLayout, options.sceneDescriptorSetLayout],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "CompositePipeline",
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
                        name: "CompositeFragmentShader",
                        binary: await fs.readBinary("shaders/Composite.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: options.format,
                    blend: {
                        blendEnable: false,
                        colorWriteMask:
                            ColorComponent.eR |
                            ColorComponent.eG |
                            ColorComponent.eB |
                            ColorComponent.eA
                    }
                }
            ],
            polygonMode: PolygonMode.eFill,
            cullMode: CullMode.eNone,
            depthTestEnable: false,
            depthWriteEnable: false
        });
    }

    run(options: CompositePassRunOptions) {
        const cmd = options.commandBuffer;
        const out = options.output;
        const extent = new UVec2(out.image.extent);

        if (extent.x === 0 || extent.y === 0) return;

        cmd.pipelineBarrier({
            image: out.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });

        cmd.setViewport(IVec2.ZERO, extent);
        cmd.setScissor(IVec2.ZERO, extent);

        cmd.beginRendering({
            offset: IVec2.ZERO,
            extent,
            colorAttachments: [
                {
                    imageView: out.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                }
            ]
        });

        cmd.bindDynamicPipeline(this.pipeline);
        cmd.bindDescriptorSets({
            descriptorSets: [options.globalBindlessDescriptorSet, options.sceneDescriptorSet],
            firstSet: 0,
            bindPoint: PipelineBindPoint.eGraphics
        });

        cmd.drawFullscreenTriangle();
        cmd.endRendering();

        cmd.pipelineBarrier({
            image: out.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
    }
}
