import {Asset} from "./Asset";
import type {Color} from "../Color";
import type {BindlessTexture} from "../render/BindlessTextureSet";
import {game} from "../main";
import {type SamplerDescriptor, SamplerFactory} from "../render/SamplerFactory";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import {TextureLoader} from "./loaders/Texture";

export enum TextureType {
    Texture2D = 'Texture2D',
    Texture3D = 'Texture3D',
    TextureCube = 'TextureCube'
}

export type TextureSamplerOptions = Partial<SamplerDescriptor>;

interface TextureOptions {
    name: string;
    id: AssetID;
    image: Image;
    type?: TextureType;
    sampler?: TextureSamplerOptions;
}

interface TextureRenderTargetOptions {
    name: string;
    id: AssetID;
    extent: UVec3 | UVec2;
    mipLevels?: number;
    type?: TextureType
    format: ImageFormat;
    sampler?: TextureSamplerOptions;
}

interface TextureFromFileOptions {
    name: string;
    id: AssetID;
    path: string;
    mipLevels?: number
    type?: TextureType
    format?: ImageFormat;
    sampler?: TextureSamplerOptions;
}

interface TextureFromColorOptions {
    name: string;
    id: AssetID;
    color: Color;
    extent: UVec3 | UVec2;
    mipLevels?: number;
    type?: TextureType;
    format?: ImageFormat;
    sampler?: TextureSamplerOptions;
}

interface TextureFromBufferOptions {
    name: string;
    id: AssetID;
    data: ArrayBufferLike;
    extent: UVec3 | UVec2;
    format: ImageFormat;
    mipLevels?: number;
    type?: TextureType;
    sampler?: TextureSamplerOptions;
}

@Library.assetClassRegistry.register({
    id: new AssetID('de8a156b-9205-4391-be0f-940125d1f11e'),
    name: 'Texture',
    description: 'An image that can be sampled in shaders or rendered to.',
    loader: new TextureLoader(),
    icon: UIIcon.Image
})
export class Texture extends Asset {
    image: Image;
    imageViews: ImageView[] = [];
    cubemapImageView?: ImageView;

    get imageView(): ImageView {
        return this.imageViews[0]!;
    }

    sampler: Sampler;
    type: TextureType;
    /** Cache ImGUITexture instances per layer; UITexture wrappers are created per call. */
    uiTextures: (ImGUITexture | undefined)[] = [];
    /** Cache cubemap ImGUITexture; UITexture wrappers are created per call. */
    uiCubemapTexture?: ImGUITexture;
    mipLevels: number;
    layers: number;
    format: ImageFormat;
    extent: UVec3;

    static CUBEMAP_FACES = ['+X', '-X', '+Y', '-Y', '+Z', '-Z'];

    getUITexture(layer: number = 0, extent?: UVec2): UITexture {
        const view = this.imageViews[layer];
        if (!view) {
            throw new Error(`Texture.getUITexture: invalid layer ${layer} (layers=${this.imageViews.length})`);
        }

        let imguiTexture = this.uiTextures[layer];
        if (!imguiTexture) {
            imguiTexture = new ImGUITexture(view, this.sampler);
            this.uiTextures[layer] = imguiTexture;
        }

        // Return a fresh wrapper each time so callers can customize rounding/label/extent independently.
        return new UITexture({
            texture: imguiTexture,
            extent: extent ?? new UVec2(this.image.extent)
        });
    }

    getUICubemapTexture(): UITexture {
        if (!this.cubemapImageView) {
            throw new Error('Texture.getUICubemapTexture: texture does not have a cubemap image view');
        }

        if (!this.uiCubemapTexture) {
            this.uiCubemapTexture = new ImGUITexture(this.cubemapImageView, this.sampler);
        }

        return new UITexture({
            texture: this.uiCubemapTexture,
            extent: new UVec2(this.image.extent)
        });
    }

    constructor(options: TextureOptions | TextureRenderTargetOptions) {
        super(options.id, options.name);

        this.type = options.type ?? TextureType.Texture2D;
        if ('image' in options) {
            this.image = options.image;
            this.mipLevels = this.image.mipLevels;
            this.layers = this.image.layers;
            this.format = this.image.format;
            this.extent = this.image.extent;

            if (this.mipLevels == -1) {
                this.mipLevels = Math.floor(Math.log2(Math.max(this.extent.x, this.extent.y))) + 1;
            }
        } else {
            this.mipLevels = options.mipLevels ?? 1;
            this.layers = options.type === TextureType.TextureCube ? 6 : 1;
            this.format = options.format;
            this.extent = new UVec3(options.extent, 1);

            if (this.mipLevels == -1) {
                this.mipLevels = Math.floor(Math.log2(Math.max(this.extent.x, this.extent.y))) + 1;
            }

            let usage = ImageUsageFlags.eSampled | ImageUsageFlags.eTransferDst | ImageUsageFlags.eTransferSrc;

            if (options.format !== ImageFormat.eD32Sfloat && options.format !== ImageFormat.eD24UnormS8Uint) {
                usage |= ImageUsageFlags.eColorAttachment;
            } else {
                usage |= ImageUsageFlags.eDepthStencilAttachment;
            }

            this.image = new Image({
                name: options.name,
                extent: this.extent,
                format: this.format,
                usage,
                type: options.type === TextureType.Texture3D ? ImageType.e3D : ImageType.e2D,
                mipLevels: this.mipLevels,
                layers: this.layers,
            });
        }

        for (let i = 0; i < this.image.layers; i++) {
            this.imageViews.push(new ImageView({
                name: options.type === TextureType.TextureCube ? `ImageView_${options.name}_face_${Texture.CUBEMAP_FACES[i]}` : `ImageView_${options.name}_layer${i}`,
                image: this.image,
                viewType: options.type === TextureType.Texture3D ? ImageViewType.e3D : ImageViewType.e2D,
                baseArrayLayer: i,
                arrayLayers: 1,
                mipLevels: this.image.mipLevels
            }));
        }

        if (options.type === TextureType.TextureCube) {
            this.cubemapImageView = new ImageView({
                name: `CubemapImageView_${options.name}`,
                image: this.image,
                viewType: ImageViewType.eCube,
                arrayLayers: 6,
                mipLevels: this.image.mipLevels
            });
        }

        const samplerDesc: SamplerDescriptor = Object.assign({
            magFilter: Filter.eLinear,
            minFilter: Filter.eLinear,
            mipmapMode: SamplerMipmapMode.eLinear,
            addressModeU: SamplerAddressMode.eRepeat,
            addressModeV: SamplerAddressMode.eRepeat,
            addressModeW: SamplerAddressMode.eRepeat,
            mipLodBias: 0.0,
            maxAnisotropy: 4.0,
            minLod: 0.0,
            maxLod: this.image.mipLevels,
            borderColor: BorderColor.eIntOpaqueBlack,
            unnormalizedCoordinates: false
        }, options.sampler);

        this.sampler = SamplerFactory.getSampler(samplerDesc);

    }

    static async createFromFile(options: TextureFromFileOptions): Promise<Texture> {
        const image = await fs.readImage(options.path, {
            format: options.format,
            mipLevels: options.mipLevels ?? -1
        });

        return new Texture({
            name: options.name,
            id: options.id,
            image: image,
            type: options.type
        });
    }

    static createFromBuffer(options: TextureFromBufferOptions): Texture {
        const image = new Image({
            name: options.name,
            extent: new UVec3(options.extent, 1),
            format: options.format,
            usage: ImageUsageFlags.eSampled | ImageUsageFlags.eTransferDst | ImageUsageFlags.eTransferSrc,
            type: ImageType.e2D,
            mipLevels: options.mipLevels ?? 1,
            layers: 1,
        });

        image.upload(options.data);

        return new Texture({
            name: options.name,
            id: options.id,
            image: image,
            type: options.type,
            mipLevels: options.mipLevels
        });
    }

    static createFromColor(options: TextureFromColorOptions): Texture {
        const extent = new UVec3(options.extent, 1);
        const layers = options.type === TextureType.TextureCube ? 6 : 1;
        const data = new Int8Array(extent.x * extent.y * extent.z * 4 * layers);

        for (let i = 0; i < extent.x * extent.y * extent.z * layers; i++) {
            data[i * 4] = options.color.r * 255;
            data[i * 4 + 1] = options.color.g * 255;
            data[i * 4 + 2] = options.color.b * 255;
            data[i * 4 + 3] = options.color.a * 255;
        }

        const image = new Image({
            name: options.name,
            extent,
            format: options.format ?? ImageFormat.eR16G16B16A16Sfloat,
            usage: ImageUsageFlags.eSampled | ImageUsageFlags.eTransferDst | ImageUsageFlags.eTransferSrc,
            type: ImageType.e2D,
            mipLevels: options.mipLevels ?? 1,
            layers
        });

        image.upload(data);

        return new Texture({
            name: options.name,
            id: options.id,
            image: image,
            type: options.type,
            mipLevels: options.mipLevels
        });
    }

    dispose() {
        // Clear cached UI handles; the underlying Image/ImageView lifetime is managed elsewhere.
        this.uiTextures = [];
        this.uiCubemapTexture = undefined;
    }

    clone(): Texture {
        throw new Error('Not implemented');
    }

    generateMipmaps(commandBuffer: CommandBuffer) {
        this.image.generateMipmaps(commandBuffer);
    }
}