import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {uint} from "./MaterialUIntType";
import {uvec4 as uvec4Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'UVec4',
    id: new AssetID('b36eef91-113e-4bc9-b8e3-7fc564c7c6ab')
})
export class MaterialUVec4Type extends MaterialValueType<UVec4, ConstructorType<UIUVec4Field>> {
    constructor() {
        super({
            name: 'uvec4',
            fieldClass: UIUVec4Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z', 'w'],
            componentType: uint(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): UVec4 {
        return new UVec4(0, 0, 0, 0);
    }

    getter(value: Value<MaterialUVec4Type>): UVec4 | (() => UVec4) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialUVec4Type>): string {
        return `uvec4(${value.data.x}, ${value.data.y}, ${value.data.z}, ${value.data.w})`;
    }

    getSchema(value: Value<MaterialUVec4Type>) {
        return uvec4Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialUVec4Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialUVec4Type> {
        return new Value({type: this as MaterialUVec4Type, data: new UVec4(...data as number[]) });
    }

    clone() {
        return new MaterialUVec4Type();
    }
}

export function uvec4() {
    return new MaterialUVec4Type();
}
