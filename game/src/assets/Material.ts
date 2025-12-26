import {Asset} from "./Asset";
import {type ModelBuffer, ModelBufferDesc} from "../render/GeometryBufferPass";
import {vertexBufferLayout} from "../RenderContext";
import {Texture} from "./Texture";
import {type Infer, type StructInstance, type StructSchema} from "../StructDesc";
import {SceneRenderer} from "../render/SceneRenderer";
import {AssetID} from "./AssetID";
import {game} from "../main";
import type {BindlessTexture} from "../render/BindlessTextureSet";
import {PerFrameResource} from "../render/PerFrameResource";
import type {ConstructorType} from "../types";
import {Library} from "../library/Library";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    type EditorPropertyData,
    instanceOfSchema
} from "../editor/editor-properties";
import type {AssetRef} from "./AssetRef";

export interface MaterialTexture {
    name: string;
    texture: AssetRef<Texture>;
}

export interface TextureUniform {
    name: string;
    type: 'texture2D' | 'textureCube';
    defaultAsset: AssetID;
}

export interface MaterialOptions<T extends StructSchema = StructSchema> {
    name?: string;
    uniformsSchema?: T;
    textureUniforms?: TextureUniform[];
    fragmentShader?: ArrayBuffer;
    id: AssetID;
}

@Library.asset
export class Material<T extends StructSchema = StructSchema> extends Asset {
    pipeline!: DynamicGraphicsPipeline;
    pipelineLayout!: PipelineLayout;

    uniforms?: StructInstance<Infer<T>>;
    uniformsSchema?: T;
    uniformsBuffer?: PerFrameResource<ConstructorType<Buffer>>;
    textureUniforms: TextureUniform[] = [];
    textures: (BindlessTexture | undefined)[] = [];

    fragmentShader?: ArrayBuffer;

    uniformDescriptorSetLayout!: DescriptorSetLayout;
    uniformDescriptorSet!: PerFrameResource<ConstructorType<DescriptorSet>>;

    constructor(options: MaterialOptions<T>) {
        const opts = Object.assign({
            name: "UnnamedMaterial",
            textureUniforms: []
        }, options);

        super(opts.id, opts.name);

        this.name = opts.name;

        this.uniformsSchema = opts.uniformsSchema;
        this.textureUniforms = opts.textureUniforms;
        this.id = options.id;

        if (options.fragmentShader) {
            this.fragmentShader = options.fragmentShader;
        }
    }

    dispose() {
        for (const tex of this.textures) {
            if (tex) {
                tex.dispose();
            }
        }
    }

    async initialize() {
        console.log(`ModelBuffer size: ${ModelBufferDesc.size}`);
        const descriptorSetLayouts: DescriptorSetLayout[] = [game.renderContext.globalBindlessDescriptorSetLayout, SceneRenderer.sceneDescriptorSetLayout];

        this.uniforms = this.uniformsSchema?.create() as StructInstance<Infer<T>>;

        if (this.uniforms) {
            this.uniformsBuffer = new PerFrameResource({
                resource: Buffer,
                resourceOptions: {
                    name: 'Material Uniforms',
                    size: this.uniforms.buffer.byteLength,
                    usage: BufferUsageFlags.eUniformBuffer | BufferUsageFlags.eTransferDst
                }
            });
            this.uniformsBuffer.markAllDirty();

            this.uniformDescriptorSetLayout = new DescriptorSetLayout({
                bindings: [
                    {
                        binding: 0,
                        descriptorType: DescriptorType.eUniformBuffer,
                        stageFlags: ShaderStage.eFragment
                    }
                ]
            });

            this.uniformDescriptorSet = new PerFrameResource({
                resource: DescriptorSet,
                resourceOptions: {
                    layout: this.uniformDescriptorSetLayout
                }
            });

            descriptorSetLayouts.push(this.uniformDescriptorSetLayout);
        }

        this.pipelineLayout = new PipelineLayout({
            name: "GeometryBufferPipelineLayout",
            descriptorSetLayouts,
            pushConstantRanges: [{
                stages: ShaderStage.eVertex,
                offset: 0,
                size: ModelBufferDesc.size
            }],
            flags: PipelineLayoutCreateFlags.eNone
        });

        this.pipeline = new DynamicGraphicsPipeline({
            name: "GeometryBufferPipeline",
            pipelineLayout: this.pipelineLayout,
            vertexBufferLayout,
            colorAttachments: [
                {
                    format: ImageFormat.eR16G16B16A16Sfloat,
                    blend: {
                        blendEnable: false,
                        colorWriteMask: ColorComponent.eR | ColorComponent.eG | ColorComponent.eB | ColorComponent.eA,
                    }
                },
                {
                    format: ImageFormat.eR16G16B16A16Sfloat,
                    blend: {
                        blendEnable: false,
                        colorWriteMask: ColorComponent.eR | ColorComponent.eG | ColorComponent.eB | ColorComponent.eA,
                    }
                },
                {
                    format: ImageFormat.eR16G16B16A16Sfloat,
                    blend: {
                        blendEnable: false,
                        colorWriteMask: ColorComponent.eR | ColorComponent.eG | ColorComponent.eB | ColorComponent.eA,
                    }
                },
                {
                    format: ImageFormat.eR8G8B8A8Unorm,
                    blend: {
                        blendEnable: false,
                        colorWriteMask: ColorComponent.eR | ColorComponent.eG | ColorComponent.eB | ColorComponent.eA,
                    }
                },
                {
                    format: ImageFormat.eR16G16B16A16Sfloat,
                    blend: {
                        blendEnable: false,
                        colorWriteMask: ColorComponent.eR | ColorComponent.eG,
                    }
                }
            ],
            depthAttachmentFormat: ImageFormat.eD32Sfloat,
            polygonMode: PolygonMode.eFill,
            cullMode: CullMode.eBack,
            depthTestEnable: true,
            depthWriteEnable: true,
            depthCompareOp: CompareOp.eLess,
            shaderStages: [
                {
                    stage: ShaderStage.eVertex,
                    module: new Shader({
                        name: "GeometryBufferVertexShader",
                        binary: await fs.readBinary("shaders/GBuffer.vert.spv"),
                        entryPoint: "main"
                    })
                },
                {
                    stage: ShaderStage.eFragment,
                    module: new Shader({
                        name: "GeometryBufferFragmentShader",
                        binary: this.fragmentShader ?? await fs.readBinary("shaders/DefaultPBRMaterial.frag.spv"),
                        entryPoint: "main"
                    })
                }
            ]
        });

        if (this.uniforms) {
            for (const texUniform of this.textureUniforms) {
                if (texUniform.defaultAsset.isNull()) {
                    console.warn(`Texture uniform ${texUniform.name} has null default asset`);
                    (this.uniforms[texUniform.name] as number) = -1;
                    this.textures.push(undefined);
                } else {
                    console.log(`Loading default texture for uniform ${texUniform.name}: ${texUniform.defaultAsset.toString()}`);
                    const textureAsset = await game.library.loadAsset(Texture, texUniform.defaultAsset);

                    const bindlessTexture = texUniform.type === 'texture2D' ?
                        game.renderContext.globalSamplers.addTexture(textureAsset) :
                        game.renderContext.globalCubeSamplers.addTexture(textureAsset);

                    (this.uniforms[texUniform.name] as number) = bindlessTexture.index;
                    this.textures.push(bindlessTexture);
                }
            }

            this.uniformDescriptorSet.forEach((set, i) => {
                set.update([
                    {
                        type: DescriptorType.eUniformBuffer,
                        binding: 0,
                        data: [{
                            buffer: this.uniformsBuffer!.get(i),
                            offset: 0,
                            range: this.uniforms!.buffer.byteLength
                        }]
                    }
                ])
            });
        }

        console.log(`Material ${this.name} initialized`);
    }

    markDirty() {
        if (this.uniformsBuffer) {
            this.uniformsBuffer.markAllDirty();
        }
    }

    bind(commandBuffer: CommandBuffer, globalBindlessDescriptorSet: DescriptorSet, sceneDescriptorSet: DescriptorSet, modelBuffer: ModelBuffer) {
        const descriptorSets = [globalBindlessDescriptorSet, sceneDescriptorSet];

        if (this.uniformsBuffer) {
            const currentFrameIndex = app.renderContext.swapChain.currentImageIndex;

            if (this.uniformsBuffer.isDirty(currentFrameIndex)) {
                this.uniformsBuffer.get(currentFrameIndex).upload(this.uniforms!.buffer);
                this.uniformsBuffer.clearDirty(currentFrameIndex);
            }

            descriptorSets.push(this.uniformDescriptorSet.get(app.renderContext.swapChain.currentImageIndex));
        }

        commandBuffer.bindDynamicPipeline(this.pipeline);

        commandBuffer.bindDescriptorSets({
            descriptorSets,
            firstSet: 0,
            bindPoint: PipelineBindPoint.eGraphics
        });

        commandBuffer.pushConstants({
            pipelineLayout: this.pipelineLayout,
            stages: ShaderStage.eVertex,
            offset: 0,
            data: modelBuffer.buffer,
            size: modelBuffer.buffer.byteLength
        })
    }

    static [EDITOR_PROPERTIES_FOR('Material')](obj: Material): EditorProperties<Material> {
        const properties: EditorPropertyData<Material>[] = [];

        if (obj.uniforms && obj.uniformsSchema) {
            properties.push({
                name: 'Uniforms',
                key: "uniforms",
                type: instanceOfSchema(obj.uniformsSchema)
            });
        }

        return {
            name: 'Material',
            properties
        };
    }

    clone() {
        return new Material<T>({
            name: this.name,
            id: AssetID.Null,
            uniformsSchema: this.uniformsSchema,
            textureUniforms: this.textureUniforms.map(u => ({...u})),
            fragmentShader: this.fragmentShader?.slice()
        });
    }

    async setTexture(name: string, textureId: AssetID) {
        const index = this.textureUniforms.findIndex(tu => tu.name === name);
        if (index === -1) {
            throw new Error(`Material does not have a texture uniform named ${name}`);
        }

        const texture = await game.library.loadAsset(Texture, textureId);

        const texUniform = this.textureUniforms[index]!;

        const bindlessTexture = texUniform.type === 'texture2D' ?
            game.renderContext.globalSamplers.addTexture(texture) :
            game.renderContext.globalCubeSamplers.addTexture(texture);

        this.textures[index]?.dispose();
        this.textures[index] = bindlessTexture;

        (this.uniforms as any)[texUniform.name] = bindlessTexture.index;

        this.markDirty();
    }

    setUniform<K extends keyof Infer<T>>(name: K, value: Infer<T>[K]) {
        (this.uniforms as any)[name] = value;
        this.markDirty();
    }
}
