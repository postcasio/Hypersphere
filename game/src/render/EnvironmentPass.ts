import {vertexBufferLayout} from "../RenderContext";
import {AssetID, type Texture, StaticMesh} from "../assets";
import {BoxGeometry} from "../geometry/BoxGeometry";

export interface EnvironmentPassInitializeOptions {
    sceneDescriptorSetLayout: DescriptorSetLayout;
    globalBindlessDescriptorSetLayout: DescriptorSetLayout;
    targetFormat: ImageFormat;
    targetDepthFormat: ImageFormat;
}

export interface EnvironmentPassRunOptions {
    sceneDescriptorSet: DescriptorSet;
    globalBindlessDescriptorSet: DescriptorSet;
    output: Texture;
    depthOutput: Texture;
    commandBuffer: CommandBuffer;
}

export class EnvironmentPass {
    pipelineLayout!: PipelineLayout;
    pipeline!: DynamicGraphicsPipeline;
    mesh!: StaticMesh;
    environmentMap?: Texture;
    irradianceMap?: Texture;

    async initialize(options: EnvironmentPassInitializeOptions) {
        this.mesh = StaticMesh.fromGeometry({
            name: "EnvironmentCube",
            id: new AssetID(),
            geometry: new BoxGeometry({width: 1, height: 1, depth: 1})
        });

        this.pipelineLayout = new PipelineLayout({
            name: "EnvironmentPipelineLayout",
            descriptorSetLayouts: [options.globalBindlessDescriptorSetLayout, options.sceneDescriptorSetLayout]
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "EnvironmentPipeline",
            pipelineLayout: this.pipelineLayout,
            vertexBufferLayout,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "EnvironmentVertexShader",
                        binary: await fs.readBinary("shaders/Environment.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "EnvironmentFragmentShader",
                        binary: await fs.readBinary("shaders/Environment.frag.spv"),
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
            depthAttachmentFormat: options.targetDepthFormat,
            polygonMode: PolygonMode.eFill,
            cullMode: CullMode.eNone,
            depthCompareOp: CompareOp.eLessOrEqual,
            depthTestEnable: true,
            depthWriteEnable: false
        });
    }

    run(options: EnvironmentPassRunOptions) {
        const cmd = options.commandBuffer;
        const extent = new UVec2(options.output.image.extent);

        cmd.beginRendering({
            extent,
            colorAttachments: [
                {
                    imageView: options.output.imageView,
                    loadOp: AttachmentLoadOp.eLoad,
                    storeOp: AttachmentStoreOp.eStore
                }
            ],
            depthAttachment: {
                imageView: options.depthOutput.imageView,
                loadOp: AttachmentLoadOp.eLoad,
                storeOp: AttachmentStoreOp.eStore
            }
        });

        cmd.setScissor(IVec2.ZERO, extent);
        cmd.setViewport(IVec2.ZERO, extent);

        cmd.bindDynamicPipeline(this.pipeline);
        cmd.bindDescriptorSets({
            descriptorSets: [options.globalBindlessDescriptorSet, options.sceneDescriptorSet]
        });

        this.mesh.bind(cmd);
        this.mesh.drawAllSubmeshes(cmd);

        cmd.endRendering();
    }
}