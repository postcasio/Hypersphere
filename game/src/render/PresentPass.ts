import {Color} from "../Color";

export interface PresentPassInitializeOptions {
    descriptorSetLayout: DescriptorSetLayout;
}

export interface PresentPassRunOptions {
    descriptorSet: DescriptorSet;
}

export class PresentPass {
    pipelineLayout!: PipelineLayout;
    pipeline!: DynamicGraphicsPipeline;

    async initialize(options: PresentPassInitializeOptions) {
        const swapChain = app.renderContext.swapChain;

        // Create pipeline layout
        this.pipelineLayout = new PipelineLayout({
            name: "MainPipelineLayout",
            descriptorSetLayouts: [options.descriptorSetLayout],
            pushConstantRanges: [],
            flags: PipelineLayoutCreateFlags.eNone
        });

        // Create dynamic graphics pipeline (no fixed render pass)
        this.pipeline = new DynamicGraphicsPipeline({
            name: "MainGraphicsPipeline",
            pipelineLayout: this.pipelineLayout,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "VertexShader",
                        binary: await fs.readBinary("shaders/FullscreenTriangle.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "FragmentShader",
                        binary: await fs.readBinary("shaders/Present.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: swapChain.format,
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

        console.log("Present initialized");
    }

    run(options: PresentPassRunOptions) {
        const renderContext = app.renderContext;
        const swapChain = renderContext.swapChain;
        const cmd = renderContext.getCurrentCommandBuffer();

        // Transition current swapchain image for color attachment output
        cmd.pipelineBarrier({
            image: swapChain.getCurrentImage(),
            newLayout: ImageLayout.eColorAttachmentOptimal
        });

        // Begin dynamic rendering directly to the current swapchain image view
        cmd.beginRendering({
            offset: IVec2.ZERO,
            extent: swapChain.extent,
            colorAttachments: [
                {
                    imageView: swapChain.getCurrentImageView(),
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                }
            ]
        });

        cmd.bindDynamicPipeline(this.pipeline);
        cmd.setViewport(IVec2.ZERO, swapChain.extent);
        cmd.setScissor(IVec2.ZERO, swapChain.extent);

        cmd.bindDescriptorSets({
            descriptorSets: [options.descriptorSet],
            firstSet: 0,
            bindPoint: PipelineBindPoint.eGraphics
        });

        cmd.drawFullscreenTriangle();

        cmd.endRendering();
    }
}