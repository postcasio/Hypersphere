import {HypergraphType} from "./HypergraphType";
import {Color} from "../../Color";
import {Value} from "../../editor/node-graph/Value";
import type {ValueType} from "../../editor/node-graph/ValueType";
import {AssetID} from "../../assets";
import {Hypergraph} from "../Hypergraph";

@Hypergraph.typeRegistry.register({
    name: 'void',
    category: 'Core',
    id: new AssetID('695d3c52-3879-4a9c-b92c-cce8a4285d05')
})
export class VoidType extends HypergraphType<void> {
    constructor() {
        super({
            name: `void`,
            pinColor: Color.BLACK
        });
    }

    deserializeValue(data: unknown): Value<VoidType> {
        return new Value({type: this as VoidType, data: undefined });
    }

    getDefaultValue(): void {

    }

    getter(value: Value<ValueType<void>>): (() => void) | undefined {
        return undefined;
    }

    serializeValue(value: Value<ValueType<void>>): any {
        return undefined;
    }

    clone() {
        return new VoidType();
    }
}

export function voidType() {
    return new VoidType();
}