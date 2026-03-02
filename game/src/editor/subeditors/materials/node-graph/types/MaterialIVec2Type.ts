import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {int} from "./MaterialIntType";
import {ivec2 as ivec2Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'IVec2',
    id: new AssetID('d90cabd3-4d37-47c2-a0d3-07f8c058cbac')
})
export class MaterialIVec2Type extends MaterialValueType<IVec2, ConstructorType<UIIVec2Field>> {
    constructor() {
        super({
            name: 'ivec2',
            fieldClass: UIIVec2Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y'],
            componentType: int(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): IVec2 {
        return new IVec2(0, 0);
    }

    getter(value: Value<MaterialIVec2Type>): IVec2 | (() => IVec2) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialIVec2Type>): string {
        return `ivec2(${value.data.x}, ${value.data.y})`;
    }

    getSchema(value: Value<MaterialIVec2Type>) {
        return ivec2Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialIVec2Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialIVec2Type> {
        return new Value({ type: this as MaterialIVec2Type, data: new IVec2(...data as number[]) });
    }

    clone() {
        return new MaterialIVec2Type();
    }
}

export function ivec2() {
    return new MaterialIVec2Type();
}

