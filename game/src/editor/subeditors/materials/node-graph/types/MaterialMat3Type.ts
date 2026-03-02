import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {mat3 as mat3Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";

@MaterialGraph.typeRegistry.register({
    name: 'Mat3',
    id: new AssetID('704dc480-a7a0-4f75-a35c-7939986bebb9')
})
export class MaterialMat3Type extends MaterialValueType<Mat3> {
    constructor() {
        super({
            name: 'mat3',
            fieldClass: null,
            isScalar: false,
            isMatrix: true,
        });
    }

    getDefaultValue(): Mat3 {
        return new Mat3();
    }

    getter(value: Value<MaterialMat3Type>): Mat3 | (() => Mat3) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialMat3Type>): string {
        return 'NOT_SUPPORTED';
    }

    getSchema(value: Value<MaterialMat3Type>) {
        return mat3Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialMat3Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialMat3Type> {
        return new Value({ type: this as MaterialMat3Type, data: new Mat3(data as number[]) });
    }

    clone() {
        return new MaterialMat3Type();
    }
}

export function mat3() {
    return new MaterialMat3Type();
}
