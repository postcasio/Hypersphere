import type {MaterialEditor} from "../MaterialEditor";
import {SubeditorTool, type SubeditorToolOptions} from "../../SubeditorTool";

export interface MaterialNodeGraphToolOptions extends SubeditorToolOptions<MaterialEditor> {

}

export class MaterialNodeGraphTool extends SubeditorTool<MaterialEditor> {

    constructor(options: MaterialNodeGraphToolOptions) {
        super(options);
        this.window.children.push(this.subeditor.graph.widget);
    }

    onRender(): void {
        super.onRender();
    }
}
