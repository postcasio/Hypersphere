import {Node, type NodeOptions} from "../editor/node-graph/Node";
import type {HypergraphAttribute} from "./HypergraphAttribute";


export interface HypergraphNodeOptions extends NodeOptions<HypergraphAttribute> {

}

export class HypergraphNode extends Node<HypergraphAttribute> {


    constructor(options: HypergraphNodeOptions) {
        super(options);
    }

    getHeaderWidgets(): UIWidget[] | null {
        return null;
    }

    getFooterWidgets(): UIWidget[] | null {
        return null;
    }
}