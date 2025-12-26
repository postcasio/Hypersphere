import type {ConstructorType} from "../../types";
import type {Asset} from "../../assets/Asset";
import {path, resolveValue} from "../../utils";
import {AssetID} from "../../assets/AssetID";
import type {AssetRecord} from "../../library/Library";
import {game} from "../../main";
import {AssetDragDropPayload} from "./AssetDragDropPayload";

interface UIAssetDropTargetOptions {
    id: string;
    assetClass: ConstructorType<Asset>
    value?: AssetID | (() => AssetID);
    onChange?: (newValue: AssetID) => void;
    width?: number;
}

export class UIAssetDropTarget extends UIDropTarget {
    idText: UIText;
    nameText: UIText;
    brick: UIBrick;

    record?: AssetRecord;

    constructor(options: UIAssetDropTargetOptions) {
        super({
            id: options.id,
            enabled: true,
            flags: UIDragDropFlags.SourceAllowNullID,
            payloadType: `Asset`,
            onDrop: async (dropPayload: UIDropPayload) => {
                const payload = AssetDragDropPayload.deserialize(dropPayload);

                if (payload.data.type !== options.assetClass) {
                    console.warn(`UIAssetDropTarget: Dropped asset has incorrect type (expected ${options.assetClass.name}, got ${payload.data.type.name})`);
                    return;
                }

                this.record = game.library.getAssetRecordById(payload.data.id)!;
                this.idText.text = this.record.id.toString();
                this.nameText.text = path.filename(this.record.path);

                options.onChange?.(this.record.id);

                const thumb = await game.editor?.thumbnailManager.getThumbnailForAsset(payload.data.id);
                const texture = thumb?.getUITexture(0, new UVec2(32, 32));
                if (texture) {
                    texture.rounding = 4.0;
                }
                this.brick.left = texture ?? new UIText({text: UIIcon.Image, fontSize: 32});

            }
        });

        const value = resolveValue(options.value);

        if (value && !value.isNull()) {
            this.record = game.library.getAssetRecordById(value)!;

            game.editor?.thumbnailManager.getThumbnailForAsset(value).then(thumb => {
                if (thumb) {
                    const tex = thumb.getUITexture(0, new UVec2(32, 32));
                    tex.rounding = 4.0;
                    this.brick.left = tex;
                }
            });

        }

        this.brick = new UIBrick({
            id: options.id + '.brick',
            left: new UIText({text: UIIcon.Image, fontSize: 32}),
            width: options.width
        });

        this.children.push(this.brick);

        this.brick.children.push(this.nameText = new UIText({
            text: `${this.record ? path.filename(this.record.path) : options.assetClass.name}`
        }));

        this.brick.children.push(this.idText = new UIText({
            text: value?.toString() ?? '',
            fontSize: 10
        }));
    }
}