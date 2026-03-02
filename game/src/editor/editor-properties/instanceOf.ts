import {constructorHasEditorSupport, type EditorPropertyType} from './EditorProperties';
import {EditorPropertyTypeImpl} from './EditorPropertyTypeImpl';
import type {ConstructorType} from "../../types";
import {UIAssetDropTarget} from "../ui/UIAssetDropTarget";
import {Asset} from "../../assets/Asset";
import {UIPropertyListNodeContainer} from "../ui/UIPropertyListNodeContainer";
import {buildPropertyListFromObject} from "./builder";

export class InstanceOfType<T extends object> extends EditorPropertyTypeImpl<T> {
    constructor(ctor: ConstructorType<T>, typeOptions?: InstanceOfOptions) {
        super((options) => {
            const hasEditorSupport = constructorHasEditorSupport(ctor);

            const swappableAsset = typeOptions?.swappableAsset ?? false;

            if (hasEditorSupport) {
                const container = new UIPropertyListNodeContainer();

                if (ctor.prototype instanceof Asset && swappableAsset) {
                    const node = new UIPropertyItem({
                        id: new UIID(options.id),
                        label: options.label,
                        fullWidth: true
                    });

                    const assetTarget = new UIAssetDropTarget({
                        id: `${options.id}.assetDropTarget`,
                        assetClass: ctor as ConstructorType<Asset>,
                        value: (options.object as Asset | undefined)?.id
                    });

                    node.children.push(assetTarget);
                    container.children.push(node);
                }

                if (options.object) {
                    const node = buildPropertyListFromObject(
                        {
                            object: options.object,
                            id: `${options.id}`,
                            heading: options.label,
                            onChange: () => {
                                options.onChange(options.object);
                            }
                        }
                    );

                    container.children.push(node);
                }
                return container;
            }

            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });

            item.children.push(new UIText({text: `${ctor.name} not implemented`}));

            return item;
        });
    }
}


export interface InstanceOfOptions {
    swappableAsset: boolean;
}

// New: instanceOf<T> factory to represent instances of arbitrary classes.
export function instanceOf<T extends object>(ctor: ConstructorType<T>, options?: InstanceOfOptions): EditorPropertyType<T> {
    return new InstanceOfType<T>(ctor, options);
}
