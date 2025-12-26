import {PresentPass} from "./render/PresentPass";
import {type Infer, struct, vec2, vec3} from "./StructDesc";
import {AssetID, Texture, TextureType} from "./assets";
import {BindlessTextureSet} from "./render/BindlessTextureSet";

export const VertexDesc = struct({
    position: vec3(),
    normal: vec3(),
    tangent: vec3(),
    bitangent: vec3(),
    uv: vec2()
}, { alignment: 'tight' });

export type Vertex = Infer<typeof VertexDesc>;

export const vertexBufferLayout = VertexDesc.toVertexBufferLayout();

export class RenderContext {
    presentPass: PresentPass = new PresentPass();

    // Descriptor set layout and set for final present texture
    presentDescriptorSetLayout!: DescriptorSetLayout;
    presentDescriptorSet!: DescriptorSet;

    globalBindlessDescriptorSetLayout!: DescriptorSetLayout;
    globalBindlessDescriptorSet!: DescriptorSet;
    globalSamplers!: BindlessTextureSet;
    globalCubeSamplers!: BindlessTextureSet;

    uiTexture!: Texture;

    async initialize() {
        // Create descriptor set layout and set used by PresentPass
        this.presentDescriptorSetLayout = new DescriptorSetLayout({
            name: 'PresentDescriptorSetLayout',
            bindings: [
                {
                    binding: 0,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: 1,
                    stageFlags: ShaderStage.eFragment
                },
                {
                    binding: 1,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: 1,
                    stageFlags: ShaderStage.eFragment
                }
            ]
        });

        this.presentDescriptorSet = new DescriptorSet({
            name: 'PresentDescriptorSet',
            layout: this.presentDescriptorSetLayout
        });

        // Initialize present pass with its descriptor set layout
        await this.presentPass.initialize({
            descriptorSetLayout: this.presentDescriptorSetLayout
        });

        this.updateUiTexture();

        const maxBindlessTextures = 768;
        const maxBindlessCubeTextures = 64;
        this.globalBindlessDescriptorSetLayout = new DescriptorSetLayout({
            name: 'GlobalSamplersDescriptorSetLayout',
            bindings: [
                {
                    binding: 0,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: maxBindlessTextures,
                    stageFlags: ShaderStage.eFragment
                },
                {
                    binding: 1,
                    descriptorType: DescriptorType.eCombinedImageSampler,
                    descriptorCount: maxBindlessCubeTextures,
                    stageFlags: ShaderStage.eFragment
                }
            ]
        });

        this.globalBindlessDescriptorSet = new DescriptorSet({
            name: 'GlobalSamplersDescriptorSet',
            layout: this.globalBindlessDescriptorSetLayout
        });

        this.globalSamplers = new BindlessTextureSet(this.globalBindlessDescriptorSet, 0, maxBindlessTextures, TextureType.Texture2D);
        this.globalCubeSamplers = new BindlessTextureSet(this.globalBindlessDescriptorSet, 1, maxBindlessCubeTextures, TextureType.TextureCube);

        console.log("RenderContext initialized");
    }

    updateUiTexture() {
        const uiImage = app.renderContext.getImGuiImage();

        this.uiTexture = new Texture({
            name: 'UI',
            id: new AssetID(),
            image: uiImage
        });

        this.presentDescriptorSet.update([
            {
                binding: 1,
                type: DescriptorType.eCombinedImageSampler,
                data: [
                    {
                        imageView: this.uiTexture.imageView,
                        sampler: this.uiTexture.sampler
                    }
                ]
            }
        ]);
    }

    // Update the present descriptor set with the texture produced by the lighting pass
    updatePresentTexture(texture: Texture) {
        this.presentDescriptorSet.update([
            {
                binding: 0,
                type: DescriptorType.eCombinedImageSampler,
                data: [
                    {
                        imageView: texture.imageView,
                        sampler: texture.sampler
                    }
                ]
            }
        ]);
    }

    getAspectRatio(): number {
        const swapChainExtent = app.renderContext.swapChain.extent;
        return swapChainExtent.x / swapChainExtent.y;
    }
}