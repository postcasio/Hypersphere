import {Texture, TextureType} from "../../assets";

export interface UITextureDebuggerOptions {
    id: string;
    texture: Texture;
}
export class UITextureDebugger extends UIContainer {
    texture: Texture;
    imguiTextures!: (ImGUITexture | undefined)[][];
    faceSelect: UISelectField;
    mipSelect: UISelectField;
    view: UITexture;

    resetImGUITextures() {
        this.imguiTextures = [];
        for (let mip = 0; mip < this.texture.mipLevels; mip++) {
            this.imguiTextures[mip] = [];
            for (let layer = 0; layer < this.texture.layers; layer++) {
                this.imguiTextures[mip]![layer] = undefined;
            }
        }
    }

    constructor(options: UITextureDebuggerOptions) {
        super();

        console.log(`Constructing ${this.constructor.name}`);
        this.texture = options.texture;

        // fill X by Y array of undefined. X = mip levels, Y = array layers
        this.resetImGUITextures()

        this.children.push(new UIText({text: `Texture Debugger: ${options.texture.name}`}));

        const handleChange = () => {
            console.log(this.constructor.name);
            console.log(this.updateView);
            this.updateView();
        }

        if (this.texture.type === TextureType.TextureCube) {
            this.faceSelect = new UISelectField({
                id: options.id + '##faceSelect',
                options: Texture.CUBEMAP_FACES,
                onChangeIndex: handleChange
            });
        }
        else {
            this.faceSelect = new UISelectField({
                id: options.id + '##faceSelect',
                options: Array.from({length: options.texture.layers}, (_, i) => `Layer ${i}`),
                onChangeIndex: handleChange
            });
        }

        this.mipSelect = new UISelectField({
            id: options.id + '##mipSelect',
            options: Array.from({length: options.texture.mipLevels}, (_, i) => `Mip Level ${i}`),
            onChangeIndex: handleChange
        });

        this.view = new UITexture({
            extent: new UVec2(720, 480)
        });

        this.children.push(this.faceSelect);
        this.children.push(this.mipSelect);
        this.children.push(this.view);

        this.updateView();
    }

    updateView() {
        const selectedMip = this.mipSelect.selectedIndex;
        const selectedLayer = this.faceSelect.selectedIndex;
        console.log(`Updating texture view to mip ${selectedMip}, layer ${selectedLayer}`);
        this.view.texture = this.getView(selectedMip, selectedLayer);
    }

    getView(mipLevel: number, arrayLayer: number): ImGUITexture {
        let imguiTexture = this.imguiTextures[mipLevel]![arrayLayer];
        if (!imguiTexture) {
            const imageView = new ImageView({
                image: this.texture.image,
                baseMipLevel: mipLevel,
                mipLevels: 1,
                baseArrayLayer: arrayLayer,
                arrayLayers: 1,
            });

            imguiTexture = new ImGUITexture(imageView, this.texture.sampler);
            this.imguiTextures[mipLevel]![arrayLayer] = imguiTexture;
        }
        return imguiTexture;
    }
}