import {Attribute, type AttributeOptions} from "../editor/node-graph/Attribute";
import type {HypergraphType} from "./types/HypergraphType";

export class HypergraphAttribute<T extends HypergraphType = HypergraphType, U extends HypergraphType[] = HypergraphType[]> extends Attribute<T, U> {
    constructor(options: AttributeOptions<HypergraphAttribute<T, U>>) {
        super(options);
    }
}