import {HypergraphType} from "./HypergraphType";
import {Color} from "../../Color";
import {Value} from "../../editor/node-graph/Value";
import  {type ValueType} from "../../editor/node-graph/ValueType";
import {AssetID} from "../../assets";
import {Hypergraph} from "../Hypergraph";

@Hypergraph.typeRegistry.register({
    name: 'any',
    category: 'Core',
    id: new AssetID('695d3c52-3879-4a9c-b92c-cce8a4285d05')
})
export class AnyType extends HypergraphType<void> {
    constructor() {
        super({
            name: `any`,
            pinColor: Color.BLACK,
            isAny: true
        });
    }

    deserializeValue(data: unknown): Value<AnyType> {
        return new Value({type: this as AnyType, data: undefined });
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
        return new AnyType();
    }

    canAccept(other: ValueType): boolean {
        return true;
    }

    equalsStrict(other: ValueType): boolean {
        return this.constructor === other.constructor;
    }
}

export function anyType() {
    return new AnyType();
}