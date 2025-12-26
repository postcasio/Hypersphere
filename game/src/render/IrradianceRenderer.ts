import {AssetID, type Texture, StaticMesh} from "../assets";
import {vertexBufferLayout} from "../RenderContext";
import {BoxGeometry} from "../geometry/BoxGeometry";
import {mat4, struct} from "../StructDesc";
import {Color} from "../Color";

export interface IrradianceRendererRunOptions {
    commandBuffer: CommandBuffer;
    inputCubemap: Texture;
    targetCubemap: Texture;
}

export interface IrradianceRendererInitializationOptions {
    format: ImageFormat;
}

export class IrradianceRenderer {
    descriptorSet!: DescriptorSet;
    descriptorSetLayout!: DescriptorSetLayout;
    pipeline!: DynamicGraphicsPipeline;
    pipelineLayout!: PipelineLayout;

    cube: StaticMesh;
    projection: Mat4;
    views: Mat4[];

    pushConstants = struct({
        projection: mat4(),
        view: mat4()
    }).create();

    constructor() {
        this.cube = StaticMesh.fromGeometry({
            name: "Cube",
            id: new AssetID(),
            geometry: new BoxGeometry({width: 1, height: 1, depth: 1})
        });

        this.projection = (new Mat4()).setPerspectiveProjection(90, 1, 0.1, 10);
        this.views = [
            (new Mat4()).lookAt(new Vec3(0, 0, 0), new Vec3(1, 0, 0), new Vec3(0, -1, 0)),
            (new Mat4()).lookAt(new Vec3(0, 0, 0), new Vec3(-1, 0, 0), new Vec3(0, -1, 0)),
            (new Mat4()).lookAt(new Vec3(0, 0, 0), new Vec3(0, -1, 0), new Vec3(0, 0, -1)),
            (new Mat4()).lookAt(new Vec3(0, 0, 0), new Vec3(0, 1, 0), new Vec3(0, 0, 1)),
            (new Mat4()).lookAt(new Vec3(0, 0, 0), new Vec3(0, 0, 1), new Vec3(0, -1, 0)),
            (new Mat4()).lookAt(new Vec3(0, 0, 0), new Vec3(0, 0, -1), new Vec3(0, -1, 0)),
        ];
    }

    async initialize(options: IrradianceRendererInitializationOptions): Promise<void> {
        this.descriptorSetLayout = new DescriptorSetLayout({
            bindings: [
                {
                    binding: 0,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    stageFlags: ShaderStage.eFragment,
                },
            ],
        });

        this.descriptorSet = new DescriptorSet({
            name: "IrradianceDescriptorSet",
            layout: this.descriptorSetLayout
        });

        this.pipelineLayout = new PipelineLayout({
            name: "IrradiancePipelineLayout",
            descriptorSetLayouts: [this.descriptorSetLayout],
            pushConstantRanges: [{
                stages: ShaderStage.eVertex,
                size: this.pushConstants.buffer.byteLength
            }],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "IrradiancePipeline",
            pipelineLayout: this.pipelineLayout,
            vertexBufferLayout,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "IrradianceVertexShader",
                        binary: await fs.readBinary("shaders/Irradiance.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "IrradianceFragmentShader",
                        binary: await fs.readBinary("shaders/Irradiance.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ],
            colorAttachments: [
                {
                    format: options.format,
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

    run(options: IrradianceRendererRunOptions): void {
        this.descriptorSet.update([
            {
                type: DescriptorType.eCombinedImageSampler,
                binding: 0,
                data: [{
                    imageView: options.inputCubemap.cubemapImageView!,
                    sampler: options.inputCubemap.sampler
                }]
            }
        ]);

        options.commandBuffer.pipelineBarrier({
            image: options.targetCubemap.image,
            newLayout: ImageLayout.eColorAttachmentOptimal,
            layerCount: options.targetCubemap.image.layers,
            mipLevelCount: options.targetCubemap.image.mipLevels
        });

        this.pushConstants.projection = this.projection;

        const extent = new UVec2(options.targetCubemap.image.extent);

        for (let i = 0; i < 6; i++) {
            options.commandBuffer.beginRendering({
                extent: extent,
                colorAttachments: [
                    {
                        imageView: options.targetCubemap.imageViews[i]!,
                        loadOp: AttachmentLoadOp.eClear,
                        storeOp: AttachmentStoreOp.eStore,
                        clearColor: Color.BLACK
                    }
                ]
            });

            options.commandBuffer.setScissor(IVec2.ZERO, extent);
            options.commandBuffer.setViewport(IVec2.ZERO, extent);

            options.commandBuffer.bindDynamicPipeline(this.pipeline);
            options.commandBuffer.bindDescriptorSets({
                descriptorSets: [this.descriptorSet]
            });

            this.pushConstants.view = this.views[i]!;
            options.commandBuffer.pushConstants({
                pipelineLayout: this.pipelineLayout,
                stages: ShaderStage.eVertex,
                data: this.pushConstants.buffer
            });

            this.cube.bind(options.commandBuffer);
            this.cube.drawAllSubmeshes(options.commandBuffer);

            options.commandBuffer.endRendering();
        }

        options.commandBuffer.pipelineBarrier({
            image: options.targetCubemap.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal,
            layerCount: options.targetCubemap.image.layers,
            mipLevelCount: options.targetCubemap.image.mipLevels
        });
    }
}

