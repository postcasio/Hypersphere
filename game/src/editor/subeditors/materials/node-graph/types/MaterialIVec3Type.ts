import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {int} from "./MaterialIntType";
import {ivec3 as ivec3Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'IVec3',
    id: new AssetID('a290a779-98e2-4570-add6-62bf6818557a')
})
export class MaterialIVec3Type extends MaterialValueType<IVec3, ConstructorType<UIIVec3Field>> {
    constructor() {
        super({
            name: 'ivec3',
            fieldClass: UIIVec3Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z'],
            componentType: int(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): IVec3 {
        return new IVec3(0, 0, 0);
    }

    getter(value: Value<MaterialIVec3Type>): IVec3 | (() => IVec3) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialIVec3Type>): string {
        return `ivec3(${value.data.x}, ${value.data.y}, ${value.data.z})`;
    }

    getSchema(value: Value<MaterialIVec3Type>) {
        return ivec3Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialIVec3Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialIVec3Type> {
        return new Value({type: this as MaterialIVec3Type, data: new IVec3(...data as number[]) });
    }

    clone() {
        return new MaterialIVec3Type();
    }
}

export function ivec3() {
    return new MaterialIVec3Type();
}
