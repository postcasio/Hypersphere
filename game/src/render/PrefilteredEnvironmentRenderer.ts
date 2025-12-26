import {AssetID, type Texture, StaticMesh} from "../assets";
import {vertexBufferLayout} from "../RenderContext";
import {BoxGeometry} from "../geometry/BoxGeometry";
import {mat4, struct, f32} from "../StructDesc";
import {Color} from "../Color";

export interface PrefilteredEnvironmentRendererRunOptions {
    commandBuffer: CommandBuffer;
    inputCubemap: Texture;
    targetCubemap: Texture;
}

export interface PrefilteredEnvironmentRendererInitializationOptions {
    format: ImageFormat;
}

export class PrefilteredEnvironmentRenderer {
    descriptorSet!: DescriptorSet;
    descriptorSetLayout!: DescriptorSetLayout;
    pipeline!: DynamicGraphicsPipeline;
    pipelineLayout!: PipelineLayout;

    cube: StaticMesh;
    projection: Mat4;
    views: Mat4[];

    pushConstants = struct({
        projection: mat4(),
        view: mat4(),
        roughness: f32()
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

    async initialize(options: PrefilteredEnvironmentRendererInitializationOptions): Promise<void> {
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
            name: "PrefilterDescriptorSet",
            layout: this.descriptorSetLayout
        });

        this.pipelineLayout = new PipelineLayout({
            name: "PrefilterPipelineLayout",
            descriptorSetLayouts: [this.descriptorSetLayout],
            pushConstantRanges: [{
                stages: ShaderStage.eVertex | ShaderStage.eFragment,
                size: this.pushConstants.buffer.byteLength
            }],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "PrefilterPipeline",
            pipelineLayout: this.pipelineLayout,
            vertexBufferLayout,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "EnvironmentPrefilterVertexShader",
                        binary: await fs.readBinary("shaders/EnvironmentPrefilter.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "EnvironmentPrefilterFragmentShader",
                        binary: await fs.readBinary("shaders/EnvironmentPrefilter.frag.spv"),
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

    run(options: PrefilteredEnvironmentRendererRunOptions): void {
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

        // Transition target to color attachment optimal for rendering mips/faces
        options.commandBuffer.pipelineBarrier({
            image: options.targetCubemap.image,
            newLayout: ImageLayout.eColorAttachmentOptimal,
            layerCount: options.targetCubemap.image.layers,
            mipLevelCount: options.targetCubemap.image.mipLevels
        });

        this.pushConstants.projection = this.projection;

        const baseExtent = new UVec2(options.targetCubemap.image.extent);
        const mipLevels = options.targetCubemap.image.mipLevels;

        for (let mip = 0; mip < mipLevels; mip++) {
            const mipWidth = Math.max(1, baseExtent.x >> mip);
            const mipHeight = Math.max(1, baseExtent.y >> mip);

            const extent = new UVec2(mipWidth, mipHeight);

            // roughness ranges [0,1] across mip levels
            this.pushConstants.roughness = mipLevels > 1 ? mip / (mipLevels - 1) : 0.0;

            for (let face = 0; face < 6; face++) {
                // Create an ImageView that targets this specific face and mip level.
                const faceImageView = new ImageView({
                    name: `Prefilter_Target_${options.targetCubemap.name}_face_${face}_mip_${mip}`,
                    image: options.targetCubemap.image,
                    viewType: ImageViewType.e2D,
                    baseMipLevel: mip,
                    mipLevels: 1,
                    baseArrayLayer: face,
                    arrayLayers: 1
                });

                options.commandBuffer.beginRendering({
                    extent: extent,
                    colorAttachments: [
                        {
                            imageView: faceImageView,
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

                this.pushConstants.view = this.views[face]!;
                options.commandBuffer.pushConstants({
                    pipelineLayout: this.pipelineLayout,
                    stages: ShaderStage.eVertex | ShaderStage.eFragment,
                    data: this.pushConstants.buffer
                });

                this.cube.bind(options.commandBuffer);
                this.cube.drawAllSubmeshes(options.commandBuffer);

                options.commandBuffer.endRendering();
            }
        }

        options.commandBuffer.pipelineBarrier({
            image: options.targetCubemap.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal,
            layerCount: options.targetCubemap.image.layers,
            mipLevelCount: options.targetCubemap.image.mipLevels
        });
    }
}
