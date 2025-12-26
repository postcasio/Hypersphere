import {Attribute, type AttributeOptions} from "../../../node-graph/Attribute";
import type {MaterialValueType} from "./types/MaterialValueType";

export class MaterialAttribute<T extends MaterialValueType = MaterialValueType, U extends MaterialValueType[] = MaterialValueType[]> extends Attribute<T, U> {
    constructor(options: AttributeOptions<MaterialAttribute<T, U>>) {
        super(options);
    }
}