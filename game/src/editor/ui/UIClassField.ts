import {UIAssetDropTarget} from "./UIAssetDropTarget";
import {Class, AssetID} from "../../assets";
import {game} from "../../main";
import {UIClassHierarchy} from "./UIClassHierarchy";
import {resolveValue} from "../../utils";

export interface UIClassFieldOptions {
    id: string;
    value?: AssetID | (() => AssetID);
    onChange?: (newValue: AssetID) => void;
    width?: number;

    /**
     * Optional class ID to use as the root of the popup hierarchy.
     * If not set (default), the popup shows the full class hierarchy roots.
     */
    rootClassId?: AssetID | string;
}

export class UIClassField extends UIContainer {
    id: string;
    target: UIAssetDropTarget;
    value?: AssetID | (() => AssetID);
    onChange?: (newValue: AssetID) => void;
    rootClassId?: AssetID | string;

    constructor(options: UIClassFieldOptions) {
        super();

        this.id = options.id;
        this.value = options.value;
        this.onChange = options.onChange;
        this.rootClassId = options.rootClassId;

        this.target = new UIAssetDropTarget({
            id: options.id,
            assetClass: Class,
            value: this.value,
            onChange: async (assetId: AssetID) => {
                const asset = await game.library.loadAsset(Class, assetId);

                console.log('UIActorClassField: Loaded actorClass asset:');

                this.updateChildren();
                this.onChange?.(assetId);
            },
            width: options.width,
            popup: this.createPopup()
        });

        this.updateChildren();
    }

    updateChildren() {
        this.children = [];
        this.children.push(this.target);
    }

    createPopup() {
        const hierarchy = new UIClassHierarchy({
            id: `${this.id}.Hierarchy`,
            heading: '',
            idColumn: false,
            onSelectClass: (node) => {
                const id = new AssetID(node.id);
                this.target.setValue(id);
                this.onChange?.(id);
                popup.open = false;
            },
            selectedId: (resolveValue(this.value) || AssetID.Null).toString(),
        });

        const defaultRoots = game.editor!.classHierarchy.getRoots();
        const rootNode = this.rootClassId ? game.editor!.classHierarchy.getNode(this.rootClassId) : undefined;
        hierarchy.setRoots(rootNode ? [rootNode] : defaultRoots);

        const popup = new UIPopup({
            id: new UIID(`${this.id}.Popup`),
            children: [
                hierarchy
            ]
        });

        return popup;
    }
}