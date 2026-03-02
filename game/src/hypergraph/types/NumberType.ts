import {HypergraphType} from "./HypergraphType";
import type {ConstructorType} from "../../types";
import {Color} from "../../Color";
import {Value} from "../../editor/node-graph/Value";
import type {ValueType} from "../../editor/node-graph/ValueType";
import {AssetID} from "../../assets";
import {Hypergraph} from "../Hypergraph";

export enum NumberTypeHint {
    None = 0,
    Float,
    Int,
    UInt,
}
export interface NumberTypeOptions {
    hint?: NumberTypeHint;
}

interface HintInfo {
    fieldClass: ConstructorType<UIFloatField> | ConstructorType<UIIntField>;
    name: string;
}

const fieldClassMap: Record<NumberTypeHint, HintInfo> = {
    [NumberTypeHint.None]: { fieldClass: UIIntField, name: 'number' },
    [NumberTypeHint.Float]: { fieldClass: UIFloatField, name: 'number<float>' },
    [NumberTypeHint.Int]: { fieldClass: UIIntField, name: 'number<int>' },
    [NumberTypeHint.UInt]: { fieldClass: UIIntField, name: 'number<uint>' },
};

@Hypergraph.typeRegistry.register({
    name: 'number',
    category: 'Core',
    id: new AssetID('9e49c327-8beb-460b-a09d-0a2a988b436e')
})
export class NumberType extends HypergraphType<number, ConstructorType<UIFloatField> | ConstructorType<UIIntField>> {
    hint: NumberTypeHint;

    constructor(options?: NumberTypeOptions) {
        const hint = options?.hint ?? NumberTypeHint.None;
        super({
            name: `${fieldClassMap[hint]!.name}`,
            fieldClass: fieldClassMap[hint]!.fieldClass,
            pinColor: Color.CYAN,
            withOptions: {
                drag: true
            }
        });
        this.hint = hint;
    }

    deserializeValue(data: unknown): Value<NumberType> {
        return new Value({type: this as NumberType, data: data as number });
    }

    getDefaultValue(): number {
        return 0;
    }

    getter(value: Value<ValueType<number>>): (() => number) | number {
        return () => value.data;
    }

    serializeValue(value: Value<ValueType<number>>): any {
        return value.data;
    }

    clone() {
        return new NumberType({hint: this.hint});
    }
}

export function number(options?: NumberTypeOptions) {
    return new NumberType(options);
}