import {EditorModal, type EditorModalOptions} from "../../../Modal";
import {AssetID} from "../../../../assets";
import {UIClassHierarchy} from "../../../ui/UIClassHierarchy";
import type {ClassHierarchyTreeNode} from "../../../ClassHierarchy";
import {assetId as actorAssetId} from "../../../../actors/Actor";
import {game} from "../../../../main";

export interface ClassPickParentModalOptions extends Omit<EditorModalOptions, 'title'> {
    /** Called when the user confirms selection. */
    onConfirm: (parentId: AssetID) => void;
    /** Called when the user cancels. */
    onCancel: () => void;
}

export class ClassPickParentModal extends EditorModal {
    private readonly onConfirmCb: (parentId: AssetID) => void;
    private readonly onCancelCb: () => void;

    private selectedNode: ClassHierarchyTreeNode | null = null;

    private hierarchy: UIClassHierarchy;
    private confirmButton: UIButton;

    constructor(options: ClassPickParentModalOptions) {
        super({
            ...options,
            title: 'Choose Parent Class'
        });

        this.onConfirmCb = options.onConfirm;
        this.onCancelCb = options.onCancel;

        // Ensure modal is shown.
        this.popup.open = true;

        this.hierarchy = new UIClassHierarchy({
            id: `${this.id}.Hierarchy`,
            heading: 'Class Hierarchy',
            height: 200,
            selectedId: actorAssetId.toString(),
            onSelectClass: (node) => {
                this.selectedNode = node;
                this.updateConfirmState();
            }
        });

        this.confirmButton = new UIButton({
            id: `${this.id}.Confirm`,
            label: 'Confirm',
            active: false,
            onClick: () => {
                const idString = this.selectedNode?.id ?? actorAssetId.toString();
                this.onConfirmCb(new AssetID(idString));
                this.popup.open = false;
            }
        });

        this.popup.children.push(
            this.hierarchy,
            new UIHorizontalContainer({
                children: [
                    new UIButton({
                        id: `${this.id}.Cancel`,
                        label: 'Cancel',
                        onClick: () => {
                            this.onCancelCb();
                            this.popup.open = false;
                        }
                    }),
                    this.confirmButton
                ]
            })
        );

        // Populate tree asynchronously.
        this.updateTree();
    }

    private updateConfirmState() {
        if (!this.selectedNode) {
            this.confirmButton.active = false;
            return;
        }

        this.confirmButton.active = true;
    }

    private async updateTree() {
        const editor = game.editor!;
        await editor.classHierarchy.rebuild(editor.library);

        this.hierarchy.setRoots(editor.classHierarchy.getRoots());
        this.hierarchy.selectedId = actorAssetId.toString();
        this.updateConfirmState();
    }
}
