import {Color} from "../Color";
import type {Texture} from "../assets";

interface LightingPassInitializeOptions {
    sceneDescriptorSetLayout: DescriptorSetLayout;
    globalBindlessDescriptorSetLayout: DescriptorSetLayout;
    format?: ImageFormat;
}

export interface LightingPassRunOptions {
    commandBuffer: CommandBuffer;
    sceneDescriptorSet: DescriptorSet;
    globalBindlessDescriptorSet: DescriptorSet;
    output: Texture; // Target render texture (color)
}

export class LightingPass {
    pipelineLayout!: PipelineLayout;
    pipeline!: DynamicGraphicsPipeline;

    async initialize(options: LightingPassInitializeOptions) {
        this.pipelineLayout = new PipelineLayout({
            name: "LightingPipelineLayout",
            descriptorSetLayouts: [options.globalBindlessDescriptorSetLayout, options.sceneDescriptorSetLayout],
            pushConstantRanges: [],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "LightingPipeline",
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
                        name: "LightingFragmentShader",
                        binary: await fs.readBinary("shaders/Lighting.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: options.format ?? ImageFormat.eR16G16B16A16Sfloat,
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

    run(options: LightingPassRunOptions) {
        const cmd = options.commandBuffer;
        const extent = new UVec2(options.output.image.extent);

        // Transition output image to color attachment layout.
        cmd.pipelineBarrier({
            image: options.output.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });

        cmd.beginRendering({
            offset: IVec2.ZERO,
            extent,
            colorAttachments: [
                {
                    imageView: options.output.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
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

        // Transition output image to shader read for potential post-processing.
        cmd.pipelineBarrier({
            image: options.output.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
    }
}
