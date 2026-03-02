import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {uint} from "./MaterialUIntType";
import {uvec3 as uvec3Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'UVec3',
    id: new AssetID('881c5acc-6ffc-49ee-8b4a-7fab03b31ee7')
})
export class MaterialUVec3Type extends MaterialValueType<UVec3, ConstructorType<UIUVec3Field>> {
    constructor() {
        super({
            name: 'uvec3',
            fieldClass: UIUVec3Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z'],
            componentType: uint(),
            withOptions: {
                drag: true
            }

        });
    }

    getDefaultValue(): UVec3 {
        return new UVec3(0, 0, 0);
    }

    getter(value: Value<MaterialUVec3Type>): UVec3 | (() => UVec3) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialUVec3Type>): string {
        return `uvec3(${value.data.x}, ${value.data.y}, ${value.data.z})`;
    }

    getSchema(value: Value<MaterialUVec3Type>) {
        return uvec3Schema({defaultValue: value.data});
    }

    serializeValue(value: Value<MaterialUVec3Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialUVec3Type> {
        return new Value({type: this as MaterialUVec3Type, data: new UVec3(...data as number[])});
    }

    clone() {
        return new MaterialUVec3Type();
    }
}

export function uvec3() {
    return new MaterialUVec3Type();
}
