import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {Color} from "../../../../../Color";
import {i32} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'Int',
    id: new AssetID('9e9044e0-e3de-4e38-b5d4-16c2f4e97adb')
})
export class MaterialIntType extends MaterialValueType<number, ConstructorType<UIIntField>> {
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

    getter(value: Value<MaterialIntType>): number | (() => number) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialIntType>): string {
        return value.data.toString();
    }

    getSchema(value: Value<MaterialIntType>) {
        return i32({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialIntType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialIntType> {
        return new Value({type: this as MaterialIntType, data: data as number });
    }

    clone() {
        return new MaterialIntType();
    }
}

export function int() {
    return new MaterialIntType();
}

