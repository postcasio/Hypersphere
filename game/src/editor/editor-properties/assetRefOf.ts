import type {ConstructorType} from "../../types";
import type {Asset} from "../../assets/Asset";
import {EditorPropertyTypeImpl} from "./EditorPropertyTypeImpl";
import type {EditorPropertyType} from "./EditorProperties";
import type {AssetRef} from "../../assets/AssetRef";
import {UIAssetDropTarget} from "../ui/UIAssetDropTarget";
import {game} from "../../main";
import {AssetID} from "../../assets";

/**
 * Editor property type for an {@link AssetRef<T>}.
 *
 * Renders a drop target filtered to the given asset class and writes updates to
 * the AssetRef by replacing it with a new instance.
 */
export class AssetRefOfType<T extends Asset> extends EditorPropertyTypeImpl<AssetRef<T>> {
    constructor(assetType: ConstructorType<T>) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id + '.item'),
                label: options.label || ''
            });

            const assetRef = options.object;

            const assetTarget = new UIAssetDropTarget({
                id: `${options.id}.assetDropTarget`,
                assetClass: assetType,
                value: () => assetRef?.id ?? AssetID.Null,
                onChange: async (newId) => {
                    const ref = await game.library.loadAsset(assetType, newId);

                    options.onChange(ref);
                }
            });

            item.children.push(assetTarget);

            return item;
        });
    }
}

export function assetRefOf<T extends Asset>(assetType: ConstructorType<T>): EditorPropertyType<AssetRef<T>> {
    return new AssetRefOfType<T>(assetType);
}
