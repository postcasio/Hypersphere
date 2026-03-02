import {HypergraphType} from "./HypergraphType";
import type {ConstructorType} from "../../types";
import {Color} from "../../Color";
import {Value} from "../../editor/node-graph/Value";
import type {ValueType} from "../../editor/node-graph/ValueType";
import {AssetID} from "../../assets";
import {Hypergraph} from "../Hypergraph";

@Hypergraph.typeRegistry.register({
    name: 'string',
    category: 'Core',
    id: new AssetID('dbccf2b0-a4d6-4a73-8b80-ead70a9ac3a5')
})
export class StringType extends HypergraphType<string, ConstructorType<UITextField>> {
    constructor() {
        super({
            name: `string`,
            fieldClass: UITextField,
            pinColor: Color.GREEN
        });
    }

    deserializeValue(data: unknown): Value<StringType> {
        return new Value({type: this as StringType, data: data as string });
    }

    getDefaultValue(): string {
        return '';
    }

    getter(value: Value<ValueType<string>>): (() => string) | string {
        return () => value.data;
    }

    serializeValue(value: Value<ValueType<string>>): any {
        return value.data;
    }

    clone() {
        return new StringType();
    }

}

export function string() {
    return new StringType();
}