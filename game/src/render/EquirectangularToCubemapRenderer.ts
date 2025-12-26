import {AssetID, type Texture, StaticMesh} from "../assets";
import {vertexBufferLayout} from "../RenderContext";
import {BoxGeometry} from "../geometry/BoxGeometry";
import {mat4, struct} from "../StructDesc";
import {Color} from "../Color";

export interface EquirectangularToCubemapRendererRunOptions {
    commandBuffer: CommandBuffer;
    equirectangularTexture: Texture;
    cubemapTexture: Texture;
}

export interface EquirectangularToCubemapRendererInitializationOptions {
    format: ImageFormat;
}

export class EquirectangularToCubemapRenderer {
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
            // +X face: look towards +X, "up" is -Y
            (new Mat4()).lookAt(
                new Vec3(0, 0, 0),
                new Vec3(1, 0, 0),
                new Vec3(0, -1, 0),
            ),

            // -X face: look towards -X, "up" is -Y
            (new Mat4()).lookAt(
                new Vec3(0, 0, 0),
                new Vec3(-1, 0, 0),
                new Vec3(0, -1, 0),
            ),

            // +Y face: look towards +Y, "up" is +Z
            (new Mat4()).lookAt(
                new Vec3(0, 0, 0),
                new Vec3(0, -1, 0),
                new Vec3(0, 0, -1),
            ),

            // -Y face: look towards -Y, "up" is -Z
            (new Mat4()).lookAt(
                new Vec3(0, 0, 0),
                new Vec3(0, 1, 0),
                new Vec3(0, 0, 1),
            ),

            // +Z face: look towards +Z, "up" is -Y
            (new Mat4()).lookAt(
                new Vec3(0, 0, 0),
                new Vec3(0, 0, 1),
                new Vec3(0, -1, 0),
            ),

            // -Z face: look towards -Z, "up" is -Y
            (new Mat4()).lookAt(
                new Vec3(0, 0, 0),
                new Vec3(0, 0, -1),
                new Vec3(0, -1, 0),
            ),
        ];
    }

    async initialize(options: EquirectangularToCubemapRendererInitializationOptions): Promise<void> {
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
            name: 'EquirectangularToCubemapDescriptorSet',
            layout: this.descriptorSetLayout
        });

        this.pipelineLayout = new PipelineLayout({
            name: "EquirectangularToCubemapPipelineLayout",
            descriptorSetLayouts: [this.descriptorSetLayout],
            pushConstantRanges: [{
                stages: ShaderStage.eVertex,
                size: this.pushConstants.buffer.byteLength
            }],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "EquirectangularToCubemapPipeline",
            pipelineLayout: this.pipelineLayout,
            vertexBufferLayout,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "EquirectangularToCubemapVertexShader",
                        binary: await fs.readBinary("shaders/EquirectangularToCubemap.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "EquirectangularToCubemapFragmentShader",
                        binary: await fs.readBinary("shaders/EquirectangularToCubemap.frag.spv"),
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

    run(options: EquirectangularToCubemapRendererRunOptions): void {
        this.descriptorSet.update([
            {
                type: DescriptorType.eCombinedImageSampler,
                binding: 0,
                data: [{
                    imageView: options.equirectangularTexture.imageView,
                    sampler: options.equirectangularTexture.sampler
                }]
            }
        ]);

        options.commandBuffer.pipelineBarrier({
            image: options.cubemapTexture.image,
            newLayout: ImageLayout.eColorAttachmentOptimal,
            layerCount: options.cubemapTexture.image.layers,
            mipLevelCount: options.cubemapTexture.image.mipLevels
        });

        this.pushConstants.projection = this.projection;

        const extent = new UVec2(options.cubemapTexture.image.extent);
        console.log(JSON.stringify(options.cubemapTexture.imageViews));

        for (let i = 0; i < 6; i++) {
            options.commandBuffer.beginRendering({
                extent: extent,
                colorAttachments: [
                    {
                        imageView: options.cubemapTexture.imageViews[i]!,
                        loadOp: AttachmentLoadOp.eClear,
                        storeOp: AttachmentStoreOp.eStore,
                        clearColor: Color.BLACK
                    }
                ]
            });

            options.commandBuffer.setScissor(IVec2.ZERO, extent)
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
            image: options.cubemapTexture.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal,
            layerCount: options.cubemapTexture.image.layers,
            mipLevelCount: options.cubemapTexture.image.mipLevels
        });
    }
}