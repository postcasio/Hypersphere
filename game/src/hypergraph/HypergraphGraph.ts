import {Graph, type GraphOptions} from "../editor/node-graph/Graph";
import {HypergraphNode} from "./HypergraphNode";
import type {HypergraphAttribute} from "./HypergraphAttribute";
import {Registry} from "../Registry";
import type {ConstructorType} from "../types";


export class HypergraphGraph extends Graph<HypergraphNode> {
    constructor(options: GraphOptions<HypergraphAttribute>) {
        super(options);
    }

    static nodeRegistry: Registry<ConstructorType<HypergraphNode>> = new Registry();


    protected createContextMenu(): UIMenu | undefined {
        const menu = new UIMenu({
            id: new UIID('node-graph-context-menu'),
            label: 'Add Node',
        });

        // Add menu items for each node
        for (const category of HypergraphGraph.nodeRegistry.getCategories()) {
            const submenu = new UIMenu({
                id: new UIID('hypergraph-node-category-' + category),
                label: category,
                children: HypergraphGraph.nodeRegistry.getByCategory(category).map(node => {
                    return new UIMenuItem({
                        label: node.info.name ?? node.item.name,
                        onClick: () => {
                            const newNode = new node.item({
                                graph: this,
                                name: node.info.name,
                                ...((node.info as any).withOptions || {})
                            });

                            this.addNode(newNode as HypergraphNode);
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