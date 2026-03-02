import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {uint} from "./MaterialUIntType";
import {uvec2 as uvec2Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'UVec2',
    id: new AssetID('329dd826-5040-4a18-8d40-13e0d5df59fc')
})
export class MaterialUVec2Type extends MaterialValueType<UVec2, ConstructorType<UIUVec2Field>> {
    constructor() {
        super({
            name: 'uvec2',
            fieldClass: UIUVec2Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y'],
            componentType: uint(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): UVec2 {
        return new UVec2(0, 0);
    }

    getter(value: Value<MaterialUVec2Type>): UVec2 | (() => UVec2) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialUVec2Type>): string {
        return `uvec2(${value.data.x}, ${value.data.y})`;
    }

    getSchema(value: Value<MaterialUVec2Type>) {
        return uvec2Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialUVec2Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialUVec2Type> {
        return new Value({type: this as MaterialUVec2Type, data: new UVec2(...data as number[]) });
    }

    clone() {
        return new MaterialUVec2Type();
    }
}

export function uvec2() {
    return new MaterialUVec2Type();
}
