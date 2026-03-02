import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {float} from "./MaterialFloatType";
import {vec4 as vec4Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'Vec4',
    id: new AssetID('ba290ef5-41cf-4716-8604-775ed6306c61')
})
export class MaterialVec4Type extends MaterialValueType<Vec4, ConstructorType<UIVec4Field>> {
    constructor() {
        super({
            name: 'vec4',
            fieldClass: UIVec4Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z', 'w'],
            componentType: float(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): Vec4 {
        return new Vec4(0, 0, 0, 0);
    }

    getter(value: Value<MaterialVec4Type>): Vec4 | (() => Vec4) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialVec4Type>): string {
        return `vec4(${value.data.x}, ${value.data.y}, ${value.data.z}, ${value.data.w})`;
    }

    getSchema(value: Value<MaterialVec4Type>) {
        return vec4Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialVec4Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialVec4Type> {
        return new Value({type: this as MaterialVec4Type, data: new Vec4(...data as number[]) });
    }

    clone() {
        return new MaterialVec4Type();
    }
}

export function vec4() {
    return new MaterialVec4Type();
}
