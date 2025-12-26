import {Node, type NodeOptions} from "../../../node-graph/Node";
import type {MaterialAttribute} from "./MaterialAttribute";
import type {Compiler} from "./compiler/Compiler";
import {AssetID, MaterialFunction} from "../../../../assets";


export interface MaterialNodeOptions extends NodeOptions<MaterialAttribute> {
    includes?: string[];
    includeFunctions?: MaterialFunction[];
}

export class MaterialNode extends Node<MaterialAttribute> {
    includes: string[] = [];
    includeFunctions: MaterialFunction[] = [];

    constructor(options: MaterialNodeOptions) {
        super(options);

        if (options.includes) {
            this.includes = options.includes;
        }
        if (options.includeFunctions) {
            this.includeFunctions = options.includeFunctions;
        }
    }

    getHeaderWidgets(): UIWidget[] | null {
        return null;
    }

    getFooterWidgets(): UIWidget[] | null {
        return null;
    }

    getCode(compiler: Compiler): string[] {
        return [];
    }
}