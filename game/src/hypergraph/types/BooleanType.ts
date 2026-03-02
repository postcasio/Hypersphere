import {HypergraphType} from "./HypergraphType";
import type {ConstructorType} from "../../types";
import {Color} from "../../Color";
import {Value} from "../../editor/node-graph/Value";
import type {ValueType} from "../../editor/node-graph/ValueType";
import {AssetID} from "../../assets";
import {Hypergraph} from "../Hypergraph";

@Hypergraph.typeRegistry.register({
    name: 'boolean',
    category: 'Core',
    id: new AssetID('757e7f2d-50b2-48f9-a8b9-5a74e954708f')
})
export class BooleanType extends HypergraphType<boolean, ConstructorType<UICheckbox>> {
    constructor() {
        super({
            name: `boolean`,
            fieldClass: UICheckbox,
            pinColor: Color.GREEN
        });
    }

    deserializeValue(data: unknown): Value<BooleanType> {
        return new Value({type: this as BooleanType, data: data as boolean });
    }

    getDefaultValue(): boolean {
        return false;
    }

    getter(value: Value<ValueType<boolean>>): (() => boolean) | boolean {
        return () => value.data;
    }

    serializeValue(value: Value<ValueType<boolean>>): any {
        return value.data;
    }

    clone() {
        return new BooleanType();
    }
}

export function boolean() {
    return new BooleanType();
}