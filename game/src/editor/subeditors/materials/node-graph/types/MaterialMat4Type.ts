import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {mat4 as mat4Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";

@MaterialGraph.typeRegistry.register({
    name: 'Mat4',
    id: new AssetID('2b8e8b73-d936-4fb2-8a72-fc9c4c535641')
})
export class MaterialMat4Type extends MaterialValueType<Mat4> {
    constructor() {
        super({
            name: 'mat4',
            fieldClass: null,
            isScalar: false,
            isMatrix: true,
        });
    }

    getDefaultValue(): Mat4 {
        return new Mat4();
    }

    getter(value: Value<MaterialMat4Type>): Mat4 | (() => Mat4) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialMat4Type>): string {
        return 'NOT_SUPPORTED';
    }

    getSchema(value: Value<MaterialMat4Type>) {
        return mat4Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialMat4Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialMat4Type> {
        return new Value({ type: this as MaterialMat4Type, data: new Mat4(data as number[]) });
    }

    clone() {
        return new MaterialMat4Type();
    }
}

export function mat4() {
    return new MaterialMat4Type();
}
