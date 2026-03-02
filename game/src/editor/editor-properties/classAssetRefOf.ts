import type {ConstructorType} from "../../types";
import {EditorPropertyTypeImpl} from "./EditorPropertyTypeImpl";
import type {EditorPropertyType} from "./EditorProperties";
import {game} from "../../main";
import {AssetID, AssetRef, Class} from "../../assets";
import {UIClassField} from "../ui/UIClassField";

/**
 * Editor property type for an {@link AssetRef<Class>}.
 *
 * Renders a drop target filtered to the given asset class.
 */
export class ClassAssetRefOf<T extends Class = Class> extends EditorPropertyTypeImpl<AssetRef<T>> {
    constructor(parentId?: AssetID) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id + '.item'),
                label: options.label || ''
            });

            const assetRef = options.object;

            const assetTarget = new UIClassField({
                id: `${options.id}.classField`,
                value: () => assetRef?.id ?? AssetID.Null,
                onChange: async (newId) => {
                    const record = game.library.getAssetRecordById(newId);
                    if (!record) {
                        throw new Error(`Couldn't get asset record for ID ${newId}`);
                    }

                    const ref = await game.library.loadAsset<T>(record);

                    options.onChange(ref);
                }
            });

            item.children.push(assetTarget);

            return item;
        });
    }
}

export function classAssetRefOf<T extends Class>(parentId?: AssetID): EditorPropertyType<AssetRef<T>> {
    return new ClassAssetRefOf<T>(parentId);
}
