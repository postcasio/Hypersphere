import type {ClassHierarchyTreeNode} from "../ClassHierarchy";
import type {UIPropertyListNode} from "./types";

export interface UIClassHierarchyOptions {
    /** Unique id prefix used for UIID generation. */
    id: string;
    /** Optional heading for the root property list. */
    heading?: string;
    /** Include the ID column */
    idColumn?: boolean;
    /** Called when a class node is selected. */
    onSelectClass?: (node: ClassHierarchyTreeNode) => void;
    /** Initial selected node id. */
    selectedId?: string | null;
    /** Optional width of the scrollable area */
    width?: number;
    /** Height of the scrollable area */
    height?: number;

}

/**
 * Scrollable class hierarchy tree widget.
 *
 * Usage:
 *  - Construct it once
 *  - Call `setRoots(...)` after rebuilding the class hierarchy
 */
export class UIClassHierarchy extends UIScrollableContainer {
    private readonly idPrefix: string;
    private tree: UIPropertyList;
    private _selectedId: string | null = null;
    idColumn: boolean = true;

    onSelectClass?: (node: ClassHierarchyTreeNode) => void;

    constructor(options: UIClassHierarchyOptions) {
        super({
            height: options.height,
            width: options.width,
        });

        this.idPrefix = options.id;
        this.onSelectClass = options.onSelectClass;
        this._selectedId = options.selectedId ?? null;
        this.idColumn = options.idColumn ?? true;

        this.tree = new UIPropertyList({
            heading: options.heading ?? "Class Hierarchy",
            expanded: true,
            id: new UIID(`${options.id}.ClassHierarchyTree`),
        });

        this.children.push(this.tree);
    }

    get selectedId() {
        return this._selectedId;
    }

    set selectedId(value: string | null) {
        this._selectedId = value;
    }

    clear() {
        this.tree.children = [];
    }

    setEmpty(label: string = "No classes found") {
        this.tree.children = [
            new UIPropertyItem({
                id: new UIID(`${this.idPrefix}.empty`),
                label,
            })
        ];
    }

    setRoots(roots: ClassHierarchyTreeNode[]) {
        this.tree.children = [];

        if (!roots.length) {
            this.setEmpty();
            return;
        }

        for (const root of roots) {
            this.tree.children.push(this.buildNode(root));
        }
    }

    private buildNode(node: ClassHierarchyTreeNode): UIPropertyListNode {
        const name = node.name?.length ? node.name : node.id;
        const hasChildren = node.children.length > 0;

        const createItem = () => new UIPropertyItem({
            id: new UIID(`${this.idPrefix}.node.${node.id}.item`),
            label: name,
            selectable: true,
            selected: () => this._selectedId === node.id,
            onSelect: (selected) => {
                if (!selected) {
                    if (this._selectedId === node.id) this._selectedId = null;
                    return;
                }

                this._selectedId = node.id;
                this.onSelectClass?.(node);
            },
            fullWidth: !this.idColumn,
            children: this.idColumn ? [new UIText({text: node.id, fontSize: 10})] : []
        });

        if (!hasChildren) {
            return createItem();
        }

        const container = new UIPropertyList({
            heading: name,
            expanded: true,
            id: new UIID(`${this.idPrefix}.node.${node.id}`),
            fieldWidget: this.idColumn ? new UIText({text: node.id, fontSize: 10}) : undefined,
            selectable: true,
            selected: () => this._selectedId === node.id,
            onSelect: (selected) => {
                if (!selected) {
                    if (this._selectedId === node.id) this._selectedId = null;
                    return;
                }

                this._selectedId = node.id;
                this.onSelectClass?.(node);
            }
        });

        for (const child of node.children) {
            container.children.push(this.buildNode(child));
        }

        return container;
    }

    findNodeById(id: string) {

    }
}
