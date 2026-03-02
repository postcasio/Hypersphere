import {Graph, type GraphOptions} from "../../../node-graph/Graph";
import {MaterialNode} from "./MaterialNode";
import type {ValueType} from "../../../node-graph/ValueType";
import type {MaterialAttribute} from "./MaterialAttribute";
import {Registry} from "../../../../Registry";
import type {ConstructorType} from "../../../../types";
import type {StructSchema} from "../../../../StructDesc";

export interface EnumInfo {
    labels?: string[];
}

export interface StructInfo {
    glslName: string;
}

export class MaterialGraph extends Graph<MaterialNode> {
    constructor(options: GraphOptions<MaterialAttribute>) {
        super(options);
    }

    static nodeRegistry: Registry<ConstructorType<MaterialNode>> = new Registry();
    static structRegistry: Registry<StructSchema<any>, StructInfo> = new Registry();
    static typeRegistry: Registry<ConstructorType<ValueType>> = new Registry();
    static enumRegistry: Registry<object, EnumInfo> = new Registry();

    protected createContextMenu(): UIMenu | undefined {
        const menu = new UIMenu({
            id: new UIID('node-graph-context-menu'),
            label: 'Add Node',
        });

        // Add menu items for each node
        for (const category of MaterialGraph.nodeRegistry.getCategories()) {
            const submenu = new UIMenu({
                id: new UIID('material-node-category-' + category),
                label: category,
                children: MaterialGraph.nodeRegistry.getByCategory(category).map(node => {
                    return new UIMenuItem({
                        label: node.info.name ?? node.item.name,
                        onClick: () => {
                            const newNode = new node.item({
                                graph: this,
                                name: node.info.name,
                                ...((node.info as any).withOptions || {})
                            });

                            this.addNode(newNode as MaterialNode);
                            newNode.widget.position = this.widget.lastRightClickPosition;
                        }
                    });
                })
            });

            menu.children.push(submenu);
        }

        return menu;
    }
}