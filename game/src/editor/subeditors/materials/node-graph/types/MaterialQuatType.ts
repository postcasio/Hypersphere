import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {float} from "./MaterialFloatType";
import {quat as quatSchema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";

@MaterialGraph.typeRegistry.register({
    name: 'Quat',
    id: new AssetID('76cf4e72-4446-457e-af49-16c77742ffa1')
})
export class MaterialQuatType extends MaterialValueType<Quat> {
    constructor() {
        super({
            name: 'quat',
            fieldClass: UIQuatField,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y', 'z', 'w'],
            componentType: float()
        });
    }

    getDefaultValue(): Quat {
        return new Quat(0, 0, 0, 1);
    }

    getter(value: Value<MaterialQuatType>): Quat | (() => Quat) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialQuatType>): string {
        return `quat(${value.data.x}, ${value.data.y}, ${value.data.z}, ${value.data.w})`;
    }

    getSchema(value: Value<MaterialQuatType>) {
        return quatSchema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialQuatType>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialQuatType> {
        return new Value({type: this as MaterialQuatType, data: new Quat(...data as number[]) });
    }

    clone() {
        return new MaterialQuatType();
    }
}

export function quat() {
    return new MaterialQuatType();
}
