import {UIAssetDropTarget} from "./UIAssetDropTarget";
import {AssetID, Texture, TextureType} from "../../assets";
import {game} from "../../main";

export interface UITextureFieldOptions {
    id: string;
    value?: AssetID | (() => AssetID);
    onChange?: (newValue: AssetID) => void;
    width?: number;
    textureType?: TextureType;
}

export class UITextureField extends UIContainer {
    target: UIAssetDropTarget;
    texture?: Texture | null;
    textureType: TextureType;
    value?: AssetID | (() => AssetID);
    onChange?: (newValue: AssetID) => void;

    constructor(options: UITextureFieldOptions) {
        super();

        this.textureType = options.textureType ?? TextureType.Texture2D;
        this.value = options.value;
        this.onChange = options.onChange;

        this.target = new UIAssetDropTarget({
            id: options.id,
            assetClass: Texture,
            value: this.value,
            onChange: async (assetId: AssetID) => {
                const asset = await game.library.loadAsset(Texture, assetId);

                if (asset.asset!.type !== this.textureType) {
                    console.warn(`UITextureField: Dropped texture asset has incorrect type (expected ${this.textureType}, got ${asset.asset!.type})`);
                    this.texture = null;
                    this.updateChildren();
                    this.onChange?.(AssetID.Null);
                    return;
                }

                console.log('UITextureField: Loaded texture asset:');

                this.updateChildren();
                this.onChange?.(assetId);
            },
            width: options.width
        });

        this.updateChildren();
    }

    calculateTextureExtent(texture: Texture): UVec2 {
        const imageAspectRatio = texture.image.extent.x / texture.image.extent.y;
        const width = 160;
        const height = width / imageAspectRatio;

        return new UVec2(width, height);
    }

    updateChildren() {
        this.children = [];
        this.children.push(this.target);
    }
}