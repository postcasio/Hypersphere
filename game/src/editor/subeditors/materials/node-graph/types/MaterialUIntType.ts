import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {Color} from "../../../../../Color";
import {u32} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'UInt',
    id: new AssetID('63dbfb34-e141-4670-b61c-b3a84f915802')
})
export class MaterialUIntType extends MaterialValueType<number, ConstructorType<UIIntField>> {
    constructor() {
        super({
            name: 'int',
            fieldClass: UIIntField,
            pinColor: Color.CYAN,
            isScalar: true,
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): number {
        return 0;
    }

    getter(value: Value<MaterialUIntType>): number | (() => number) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialUIntType>): string {
        return value.data.toString();
    }

    getSchema(value: Value<MaterialUIntType>) {
        return u32({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialUIntType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialUIntType> {
        return new Value({type: this as MaterialUIntType, data: data as number});
    }

    clone() {
        return new MaterialUIntType();
    }
}

export function uint() {
    return new MaterialUIntType();
}

