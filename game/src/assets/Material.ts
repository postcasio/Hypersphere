import {Asset} from "./Asset";
import {ModelBufferDesc} from "../render/GeometryBufferPass";
import {vertexBufferLayout} from "../RenderContext";
import {type Infer, type StructInstance, type StructSchema} from "../StructDesc";
import {SceneRenderer} from "../render/SceneRenderer";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    type EditorPropertyData,
    instanceOfSchema
} from "../editor/editor-properties";
import {MaterialLoader} from "./loaders/Material";
import {MaterialInstance} from "./MaterialInstance";
import {game} from "../main";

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

@Library.assetClassRegistry.register({
    id: new AssetID('f1199b6b-991a-4332-8bfe-11a01722c561'),
    name: 'Material',
    description: 'A material asset defining surface properties for rendering.',
    loader: new MaterialLoader(),
    icon: UIIcon.Texture,
})
export class Material<T extends StructSchema = StructSchema> extends Asset {
    pipeline!: DynamicGraphicsPipeline;
    pipelineLayout!: PipelineLayout;

    // Schema and defaults - these define the material's uniform structure
    uniformsSchema?: T;
    defaultUniforms?: StructInstance<Infer<T>>;
    textureUniforms: TextureUniform[] = [];

    fragmentShader?: ArrayBuffer;

    // Descriptor set layout for uniform buffer (shared by all instances)
    uniformDescriptorSetLayout?: DescriptorSetLayout;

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
        // Material doesn't own instance-specific resources anymore
        // Instances are responsible for their own cleanup
    }

    async initialize() {
        console.log(`ModelBuffer size: ${ModelBufferDesc.size}`);
        const descriptorSetLayouts: DescriptorSetLayout[] = [
            // @ts-ignore - game is available at runtime
            game.renderContext.globalBindlessDescriptorSetLayout,
            SceneRenderer.sceneDescriptorSetLayout
        ];

        // Create default uniforms from schema (used as template for instances)
        this.defaultUniforms = this.uniformsSchema?.create() as StructInstance<Infer<T>>;

        if (this.defaultUniforms) {
            this.uniformDescriptorSetLayout = new DescriptorSetLayout({
                bindings: [
                    {
                        binding: 0,
                        descriptorType: DescriptorType.eUniformBuffer,
                        stageFlags: ShaderStage.eFragment
                    }
                ]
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

        console.log(`Material ${this.name} initialized`);
    }

    /**
     * Create a new MaterialInstance from this material.
     * The instance will have its own uniform buffer initialized with the material's default values.
     */
    async createInstance(name?: string): Promise<MaterialInstance> {
        const instance = new MaterialInstance({
            id: AssetID.Null,
            name: name ?? `${this.name}.instance`,
            material: this
        });
        await instance.initialize();
        return instance;
    }

    static [EDITOR_PROPERTIES_FOR('Material')](obj: Material): EditorProperties<Material> {
        const properties: EditorPropertyData<Material>[] = [];

        if (obj.defaultUniforms && obj.uniformsSchema) {
            properties.push({
                name: 'Default Uniforms',
                key: "defaultUniforms",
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
}
