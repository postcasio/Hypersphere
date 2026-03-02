import type {MaterialLibraryEditor} from "../MaterialLibraryEditor";
import {SubeditorTool, type SubeditorToolOptions} from "../../SubeditorTool";
import type {MaterialFunction} from "../../../../assets";
import {MaterialGraph} from "../../materials/node-graph/MaterialGraph";
import {MaterialFunctionOutputNode} from "../../materials/node-graph/nodes/MaterialFunctionOutputNode";
import {Serializer as GraphSerializer} from "../../../node-graph/Serializer";
import {MaterialAttribute} from "../../materials/node-graph/MaterialAttribute";
import "../../materials/node-graph/nodes/init";

export interface MaterialLibraryFunctionToolOptions extends SubeditorToolOptions<MaterialLibraryEditor> {
}

export class MaterialLibraryFunctionTool extends SubeditorTool<MaterialLibraryEditor> {
    graph?: MaterialGraph;
    outputNode?: MaterialFunctionOutputNode;
    selectedFunction?: MaterialFunction;

    constructor(options: MaterialLibraryFunctionToolOptions) {
        super(options);
        this.showEmptyState();
    }

    private showEmptyState() {
        this.window.children.length = 0;
        this.window.children.push(new UIText({text: 'Select a function to edit.'}));
    }

    async setFunction(fn?: MaterialFunction) {
        this.selectedFunction = fn;
        this.window.children.length = 0;

        if (!fn) {
            this.graph = undefined;
            this.outputNode = undefined;
            this.showEmptyState();
            return;
        }

        // Create graph for this function.
        this.graph = new MaterialGraph({
            container: this,
            id: 'graph_' + this.subeditor.asset.id.toString(),
            onAttributeChange: (attr) => this.subeditor.handleAttributeChange(attr),
            onLinkCreated: () => this.subeditor.handleGraphChange(),
            onLinkDestroyed: () => this.subeditor.handleGraphChange(),
        });

        // Default output node.
        this.outputNode = new MaterialFunctionOutputNode({
            name: 'Output',
            graph: this.graph,
            alwaysOpen: true
        });
        this.graph.addNode(this.outputNode);

        // If we have serialized graph, load it.
        if (fn.graph) {
            try {
                const gs = new GraphSerializer();
                await gs.deserializeGraph(fn.graph, this.graph, MaterialGraph.nodeRegistry, MaterialGraph.typeRegistry, MaterialAttribute);

                const found = this.graph.nodes.find(n => n instanceof MaterialFunctionOutputNode) as MaterialFunctionOutputNode | undefined;
                if (found) {
                    this.outputNode = found;
                }
            } catch (e) {
                console.error(`Failed to deserialize function graph: ${e}`);
            }
        }

        this.window.children.push(this.graph.widget);
    }

    /** Called by the editor when saving. */
    serializeSelectedFunctionGraph(): unknown {
        if (!this.selectedFunction) {
            return undefined;
        }

        if (!this.graph) {
            return this.selectedFunction.graph;
        }

        const gs = new GraphSerializer();
        return gs.serializeGraph(this.graph, MaterialGraph.nodeRegistry, MaterialGraph.typeRegistry);
    }
}
