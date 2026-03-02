import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {float} from "./MaterialFloatType";
import {vec2 as vec2Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";
import type {ConstructorType} from "../../../../../types";

@MaterialGraph.typeRegistry.register({
    name: 'Vec2',
    id: new AssetID('24494ddb-f934-4f90-a086-d3decd4dc20c')
})
export class MaterialVec2Type extends MaterialValueType<Vec2, ConstructorType<UIVec2Field>> {
    constructor() {
        super({
            name: 'vec2',
            fieldClass: UIVec2Field,
            isScalar: false,
            isVector: true,
            vectorComponents: ['x', 'y'],
            componentType: float(),
            withOptions: {
                drag: true
            }
        });
    }

    getDefaultValue(): Vec2 {
        return new Vec2(0, 0);
    }

    getter(value: Value<MaterialVec2Type>): Vec2 | (() => Vec2) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialVec2Type>): string {
        return `vec2(${value.data.x}, ${value.data.y})`;
    }

    getSchema(value: Value<MaterialVec2Type>) {
        return vec2Schema({ defaultValue: value.data });
    }

    serializeValue(value: Value<MaterialVec2Type>): any {
        return value.data.toArray();
    }

    deserializeValue(data: unknown): Value<MaterialVec2Type> {
        return new Value({type: this as MaterialVec2Type, data: new Vec2(...data as number[]) });
    }

    clone() {
        return new MaterialVec2Type();
    }
}

export function vec2() {
    return new MaterialVec2Type();
}
