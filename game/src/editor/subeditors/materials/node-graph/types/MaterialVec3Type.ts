import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {float} from "./MaterialFloatType";
import {vec3 as vec3Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'Vec3',
    id: new AssetID('e6e31fec-b9af-4135-b6c1-6cb4cb667a7f')
})
export class MaterialVec3Type extends MaterialValueType<Vec3, ConstructorType<UIVec3Field>> {
    constructor() {
        super({
            name: 'vec3',
            fieldClass: UIVec3Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z'],
            componentType: float(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): Vec3 {
        return new Vec3(0, 0, 0);
    }

    getter(value: Value<MaterialVec3Type>): Vec3 | (() => Vec3) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialVec3Type>): string {
        return `vec3(${value.data.x}, ${value.data.y}, ${value.data.z})`;
    }

    getSchema(value: Value<MaterialVec3Type>) {
        return vec3Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialVec3Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialVec3Type> {
        return new Value({type: this as MaterialVec3Type, data: new Vec3(...data as number[]) });
    }

    clone() {
        return new MaterialVec3Type();
    }
}

export function vec3() {
    return new MaterialVec3Type();
}