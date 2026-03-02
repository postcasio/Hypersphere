import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {Color} from "../../../../../Color";
import {bool as boolSchema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";

@MaterialGraph.typeRegistry.register({
    name: 'Boolean',
    id: new AssetID('cb28b99e-a340-4506-8232-5eb02af017d4'),
})
export class MaterialBoolType extends MaterialValueType<boolean> {
    constructor() {
        super({
            name: 'bool',
            fieldClass: UICheckbox,
            pinColor: Color.GREEN,
            isScalar: true,
        });
    }

    getDefaultValue(): boolean {
        return false;
    }

    getter(value: Value<MaterialBoolType>): boolean | (() => boolean) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialBoolType>): string {
        return value.data ? 'true' : 'false';
    }

    getSchema(value: Value<MaterialBoolType>) {
        return boolSchema({defaultValue: value.data});
    }

    serializeValue(value: Value<MaterialBoolType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialBoolType> {
        return new Value({type: this as MaterialBoolType, data: Boolean(data)});
    }

    clone() {
        return new MaterialBoolType();
    }
}

export function bool() {
    return new MaterialBoolType();
}

