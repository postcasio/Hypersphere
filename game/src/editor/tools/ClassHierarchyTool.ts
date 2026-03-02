import type {EditorToolOptions} from "../Tool";
import {EditorTool} from "../Tool";
import type {ClassHierarchyTreeNode} from "../ClassHierarchy";
import {UIClassHierarchy} from "../ui/UIClassHierarchy";

export interface ClassHierarchyToolOptions extends EditorToolOptions {
    /** Called when a class node is selected. */
    onSelectClass?: (node: ClassHierarchyTreeNode) => void;
}

export class ClassHierarchyTool extends EditorTool {
    private hierarchy: UIClassHierarchy;
    onSelectClass?: (node: ClassHierarchyTreeNode) => void;

    constructor(options: ClassHierarchyToolOptions) {
        super(options);

        this.onSelectClass = options.onSelectClass;

        const toolbar = new UIToolbar({
            children: [
                new UIButton({
                    id: `${this.id}.refresh`,
                    label: "Refresh",
                    onClick: () => this.updateTree(),
                })
            ]
        });

        this.hierarchy = new UIClassHierarchy({
            id: `${this.id}`,
            heading: "Class Hierarchy",
            onSelectClass: (node) => this.onSelectClass?.(node),
        });

        this.window.children.push(toolbar);
        this.window.children.push(this.hierarchy);

        this.updateTree();
    }

    private async updateTree() {
        await this.editor.classHierarchy.rebuild(this.editor.library);
        this.hierarchy.setRoots(this.editor.classHierarchy.getRoots());
    }

    onRender() {
        super.onRender();
    }
}
