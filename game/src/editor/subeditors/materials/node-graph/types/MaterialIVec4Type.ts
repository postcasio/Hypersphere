import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {int} from "./MaterialIntType";
import {ivec4 as ivec4Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'IVec4',
    id: new AssetID('f96cb159-40fe-4faf-894a-b09e991b1874')
})
export class MaterialIVec4Type extends MaterialValueType<IVec4, ConstructorType<UIIVec4Field>> {
    constructor() {
        super({
            name: 'ivec4',
            fieldClass: UIIVec4Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z', 'w'],
            componentType: int(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): IVec4 {
        return new IVec4(0, 0, 0, 0);
    }

    getter(value: Value<MaterialIVec4Type>): IVec4 | (() => IVec4) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialIVec4Type>): string {
        return `ivec4(${value.data.x}, ${value.data.y}, ${value.data.z}, ${value.data.w})`;
    }

    getSchema(value: Value<MaterialIVec4Type>) {
        return ivec4Schema({defaultValue: value.data});
    }

    serializeValue(value: Value<MaterialIVec4Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialIVec4Type> {
        return new Value({ type: this as MaterialIVec4Type, data: new IVec4(...data as number[]) });
    }

    clone() {
        return new MaterialIVec4Type();
    }
}

export function ivec4() {
    return new MaterialIVec4Type();
}
