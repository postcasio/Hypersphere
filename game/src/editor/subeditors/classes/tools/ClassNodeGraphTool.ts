import type {ClassEditor} from "../ClassEditor";
import {SubeditorTool, type SubeditorToolOptions} from "../../SubeditorTool";
import {HypergraphGraph} from "../../../../hypergraph";

export interface NodeGraphToolOptions extends SubeditorToolOptions<ClassEditor> {

}

export class ClassNodeGraphTool extends SubeditorTool<ClassEditor> {
    graph: HypergraphGraph;

    constructor(options: NodeGraphToolOptions) {
        super(options);

        this.graph = new HypergraphGraph({
            container: this,
            id: `hypergraph_${this.subeditor.asset.id.toString()}`,
        });

        this.window.children.push(this.graph.widget);
    }

    onRender(): void {
        super.onRender();
    }
}

