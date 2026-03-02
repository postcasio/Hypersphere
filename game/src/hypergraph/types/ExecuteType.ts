import {HypergraphType} from "./HypergraphType";
import {Color} from "../../Color";
import {Value} from "../../editor/node-graph/Value";
import type {ValueType} from "../../editor/node-graph/ValueType";
import {AssetID} from "../../assets";
import {Hypergraph} from "../Hypergraph";

@Hypergraph.typeRegistry.register({
    name: 'execute',
    category: 'Core',
    id: new AssetID('c0e15f4a-18dc-4164-b2d1-587f82a229f4')
})
export class ExecuteType extends HypergraphType<void> {
    constructor() {
        super({
            name: `execute`,
            pinColor: Color.WHITE,
            isExecute: true,
            multiInput: true
        });
    }

    deserializeValue(data: unknown): Value<ExecuteType> {
        return new Value({type: this as ExecuteType, data: data as void });
    }

    getDefaultValue(): void {

    }

    getter(value: Value<ValueType<void>>): (() => void) | void {
        return () => value.data;
    }

    serializeValue(value: Value<ValueType<void>>): any {
        return value.data;
    }

    clone() {
        return new ExecuteType();
    }
}

export function execute() {
    return new ExecuteType();
}