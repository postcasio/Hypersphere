import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {Color} from "../../../../../Color";
import {f32} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'Float',
    id: new AssetID('08e49530-20e6-433f-b8d7-c488621eb16d')
})
export class MaterialFloatType extends MaterialValueType<number, ConstructorType<UIFloatField>> {
    constructor() {
        super({
            name: 'float',
            fieldClass: UIFloatField,
            pinColor: Color.PURPLE,
            isScalar: true,
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): number {
        return 0;
    }

    getter(value: Value<MaterialFloatType>): number | (() => number) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialFloatType>): string {
        return value.data.toString();
    }

    getSchema(value: Value<MaterialFloatType>) {
        return f32({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialFloatType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialFloatType> {
        return new Value({type: this as MaterialFloatType, data: data as number });
    }

    clone() {
        return new MaterialFloatType();
    }
}

export function float() {
    return new MaterialFloatType();
}

