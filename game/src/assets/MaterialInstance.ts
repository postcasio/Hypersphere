import {Asset} from "./Asset";
import {Material} from "./Material";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import {type Infer, type StructInstance, type StructSchema} from "../StructDesc";
import {PerFrameResource} from "../render/PerFrameResource";
import type {ConstructorType} from "../types";
import type {BindlessTexture} from "../render/BindlessTextureSet";
import {Texture} from "./Texture";
import {game} from "../main";
import {type ModelBuffer} from "../render/GeometryBufferPass";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    type EditorPropertyData,
    instanceOfSchema
} from "../editor/editor-properties";
import {MaterialInstanceLoader} from "./loaders/MaterialInstance";

export interface MaterialInstanceOptions {
    id: AssetID;
    name?: string;
    material: Material;
}

@Library.assetClassRegistry.register({
    id: new AssetID('715f2f17-f61f-44e7-b452-98ebc1db7e9f'),
    name: 'MaterialInstance',
    description: 'An instance of a material with overridden parameters.',
    loader: new MaterialInstanceLoader(),
})
export class MaterialInstance extends Asset {
    material: Material;

    // Instance-specific uniform data
    uniforms?: StructInstance<Infer<StructSchema>>;
    uniformsBuffer?: PerFrameResource<ConstructorType<Buffer>>;
    textures: (BindlessTexture | undefined)[] = [];

    // Instance-specific descriptor set
    uniformDescriptorSet?: PerFrameResource<ConstructorType<DescriptorSet>>;

    constructor(options: MaterialInstanceOptions) {
        super(options.id, options.name ?? `${options.material.name}.instance`);

        this.material = options.material;
    }

    /**
     * Initialize the instance's GPU resources.
     * Creates uniform buffer and loads default textures from the base material.
     */
    async initialize(): Promise<void> {
        const material = this.material;

        // Create instance-specific uniforms by cloning material defaults
        if (material.uniformsSchema) {
            this.uniforms = material.uniformsSchema.create() as StructInstance<Infer<StructSchema>>;

            // Copy default values from material if available
            if (material.defaultUniforms) {
                new Uint8Array(this.uniforms.buffer).set(new Uint8Array(material.defaultUniforms.buffer));
            }

            this.uniformsBuffer = new PerFrameResource({
                resource: Buffer,
                resourceOptions: {
                    name: `MaterialInstance_${this.name}_Uniforms`,
                    size: this.uniforms.buffer.byteLength,
                    usage: BufferUsageFlags.eUniformBuffer | BufferUsageFlags.eTransferDst
                }
            });
            this.uniformsBuffer.markAllDirty();

            if (material.uniformDescriptorSetLayout) {
                this.uniformDescriptorSet = new PerFrameResource({
                    resource: DescriptorSet,
                    resourceOptions: {
                        layout: material.uniformDescriptorSetLayout
                    }
                });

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
                    ]);
                });
            }
        }

        // Load default textures from material's texture uniforms
        for (const texUniform of material.textureUniforms) {
            if (texUniform.defaultAsset.isNull()) {
                console.warn(`Texture uniform ${texUniform.name} has null default asset`);
                if (this.uniforms) {
                    (this.uniforms[texUniform.name] as number) = -1;
                }
                this.textures.push(undefined);
            } else {
                console.log(`Loading default texture for uniform ${texUniform.name}: ${texUniform.defaultAsset.toString()}`);
                const textureAsset = await game.library.loadAsset(Texture, texUniform.defaultAsset);

                const bindlessTexture = texUniform.type === 'texture2D' ?
                    game.renderContext.globalSamplers.addTexture(textureAsset) :
                    game.renderContext.globalCubeSamplers.addTexture(textureAsset);

                if (this.uniforms) {
                    (this.uniforms[texUniform.name] as number) = bindlessTexture.index;
                }
                this.textures.push(bindlessTexture);
            }
        }

        console.log(`MaterialInstance ${this.name} initialized`);
    }

    /**
     * Mark the uniform buffer as dirty so it will be re-uploaded on next bind.
     */
    markDirty(): void {
        if (this.uniformsBuffer) {
            this.uniformsBuffer.markAllDirty();
        }
    }

    /**
     * Bind this material instance for rendering.
     */
    bind(commandBuffer: CommandBuffer, globalBindlessDescriptorSet: DescriptorSet, sceneDescriptorSet: DescriptorSet, modelBuffer: ModelBuffer): void {
        const descriptorSets = [globalBindlessDescriptorSet, sceneDescriptorSet];

        if (this.uniformsBuffer && this.uniformDescriptorSet) {
            const currentFrameIndex = app.renderContext.swapChain.currentImageIndex;

            if (this.uniformsBuffer.isDirty(currentFrameIndex)) {
                this.uniformsBuffer.get(currentFrameIndex).upload(this.uniforms!.buffer);
                this.uniformsBuffer.clearDirty(currentFrameIndex);
            }

            descriptorSets.push(this.uniformDescriptorSet.get(currentFrameIndex));
        }

        commandBuffer.bindDynamicPipeline(this.material.pipeline);

        commandBuffer.bindDescriptorSets({
            descriptorSets,
            firstSet: 0,
            bindPoint: PipelineBindPoint.eGraphics
        });

        commandBuffer.pushConstants({
            pipelineLayout: this.material.pipelineLayout,
            stages: ShaderStage.eVertex,
            offset: 0,
            data: modelBuffer.buffer,
            size: modelBuffer.buffer.byteLength
        });
    }

    /**
     * Set a texture uniform by name.
     */
    async setTexture(name: string, textureId: AssetID): Promise<void> {
        const index = this.material.textureUniforms.findIndex(tu => tu.name === name);
        if (index === -1) {
            throw new Error(`Material does not have a texture uniform named ${name}`);
        }

        const texture = await game.library.loadAsset(Texture, textureId);

        const texUniform = this.material.textureUniforms[index]!;

        const bindlessTexture = texUniform.type === 'texture2D' ?
            game.renderContext.globalSamplers.addTexture(texture) :
            game.renderContext.globalCubeSamplers.addTexture(texture);

        this.textures[index]?.dispose();
        this.textures[index] = bindlessTexture;

        if (this.uniforms) {
            (this.uniforms as any)[texUniform.name] = bindlessTexture.index;
        }

        this.markDirty();
    }

    /**
     * Set a uniform value by name.
     */
    setUniform<T extends StructSchema, K extends keyof Infer<T>>(name: K, value: Infer<T>[K]): void {
        if (this.uniforms) {
            (this.uniforms as any)[name] = value;
            this.markDirty();
        }
    }

    dispose(): void {
        for (const tex of this.textures) {
            if (tex) {
                tex.dispose();
            }
        }
        // Note: We don't dispose the base material - it may be shared by other instances
    }

    clone(): MaterialInstance {
        const cloned = new MaterialInstance({
            id: AssetID.Null,
            name: this.name,
            material: this.material  // Reference same base material
        });

        // Copy uniform values if present
        if (this.uniforms && cloned.material.uniformsSchema) {
            cloned.uniforms = cloned.material.uniformsSchema.create() as StructInstance<Infer<StructSchema>>;
            new Uint8Array(cloned.uniforms.buffer).set(new Uint8Array(this.uniforms.buffer));
        }

        return cloned;
    }

    static [EDITOR_PROPERTIES_FOR('MaterialInstance')](obj: MaterialInstance): EditorProperties<MaterialInstance> {
        const properties: EditorPropertyData<MaterialInstance>[] = [];

        if (obj.uniforms && obj.material.uniformsSchema) {
            properties.push({
                name: 'Uniforms',
                key: "uniforms",
                type: instanceOfSchema(obj.material.uniformsSchema)
            });
        }

        return {
            name: 'MaterialInstance',
            properties
        };
    }
}