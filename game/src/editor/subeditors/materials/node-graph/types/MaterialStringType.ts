import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import type {Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets/AssetID";

@MaterialGraph.typeRegistry.register({
    name: 'String',
    id: new AssetID('f1fdbbfe-0d68-4be7-b306-d2d036d8fbee')
})
export class MaterialStringType extends MaterialValueType<string> {
    constructor() {
        super({
            name: 'string',
            fieldClass: UITextField,
            isScalar: true,
        });
    }

    getDefaultValue(): string {
        return "";
    }

    getter(value: Value<MaterialStringType>): string | (() => string) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialStringType>): string {
        return 'NOT_SUPPORTED';
    }

    getSchema(value: Value<MaterialStringType>): Schema {
        throw new Error("Cannot get schema for string type in material node graph.");
    }

    serializeValue(value: Value<MaterialStringType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialStringType> {
        return new Value({type: this as MaterialStringType, data: data as string});
    }

    clone() {
        return new MaterialStringType();
    }
}

export function string() {
    return new MaterialStringType();
}

