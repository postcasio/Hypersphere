import type {ConstructorType} from "../../types";
import type {Asset} from "../../assets/Asset";
import {resolveValue} from "../../utils";
import {AssetID} from "../../assets/AssetID";
import {type AssetRecord, Library} from "../../library/Library";
import {game} from "../../main";
import {AssetDragDropPayload} from "./AssetDragDropPayload";

interface UIAssetDropTargetOptions {
    id: string;
    assetClass: ConstructorType<Asset>
    value?: AssetID | (() => AssetID);
    onChange?: (newValue: AssetID) => void;
    width?: number;
    popup?: UIPopup;
}

export class UIAssetDropTarget extends UIDropTarget {
    idText: UIText;
    nameText: UIText;
    brick: UIBrick;
    value: AssetID | (() => AssetID);
    assetClass: ConstructorType<Asset>;

    constructor(options: UIAssetDropTargetOptions) {
        super({
            id: options.id,
            enabled: true,
            flags: UIDragDropFlags.SourceAllowNullID,
            payloadType: `Asset`,
            onDrop: async (dropPayload: UIDropPayload) => {
                console.log(dropPayload);
                const payload = AssetDragDropPayload.deserialize(dropPayload);

                if (payload.data.type !== options.assetClass) {
                    console.warn(payload.data);
                    console.warn(`UIAssetDropTarget: Dropped asset has incorrect type (expected ${options.assetClass.name}, got ${payload.data.type.name})`);
                    return;
                }

                this.setValue(payload.data.id);

                options.onChange?.(payload.data.id);
            }
        });

        this.assetClass = options.assetClass;

        this.value = options.value ?? AssetID.Null;

        const value = resolveValue(this.value);

        this.brick = new UIBrick({
            id: options.id + '.brick',
            left: this.getBrickIcon(),
            width: options.width,
            popup: options.popup
        });


        if (!value.isNull()) {
            this.requestAssetThumbnail();
        }

        this.children.push(this.brick);

        this.brick.children.push(this.nameText = new UIText({
            text: this.getAssetName(),
        }));

        this.brick.children.push(this.idText = new UIText({
            text: value?.toString() ?? '',
            fontSize: 10
        }));
    }

    setValue(id: AssetID) {
        const currentValue = resolveValue(this.value);

        if (currentValue && currentValue.equals(id)) {
            return;
        }

        this.value = id;

        this.idText.text = id.toString();

        const record = game.library.getAssetRecordById(id);
        this.nameText.text = this.getAssetName();

        if (!id.isNull()) {
            this.requestAssetThumbnail();
        }
    }

    getBrickIcon() {
        let icon: string = UIIcon.InsertDriveFile;

        const id = resolveValue(this.value);

        if (!id.isNull()) {
            const assetTypeReg = Library.assetClassRegistry.getRegistrationById(id);
            if (assetTypeReg && assetTypeReg.info.icon) {
                icon = assetTypeReg.info.icon;
            }
        }

        return new UIText({text: icon, fontSize: 32});
    }

    requestAssetThumbnail() {
        const value = resolveValue(this.value);

        const record = game.library.getAssetRecordById(value)!;

        game.editor?.thumbnailManager.getThumbnailForAsset(value).then(thumb => {
            if (thumb) {
                const tex = thumb.getUITexture(0, new UVec2(32, 32));
                tex.rounding = 4.0;
                this.brick.left = tex;
            }
        });
    }

    getAssetName() {
        const id = resolveValue(this.value);

        if (id.isNull()) {
            return '(None)';
        }

        const record = game.library.getAssetRecordById(id);

        return `${(record && record.name) || this.assetClass.name}`
    }
}