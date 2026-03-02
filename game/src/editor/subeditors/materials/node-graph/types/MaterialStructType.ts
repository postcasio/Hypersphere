import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import type {ValueType} from "../../../../node-graph/ValueType";
import {i32} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets";
import z from "zod";

export const SerializeMaterialStructTypeSchema = z.object({
    id: z.string().transform(id => new AssetID(id)).optional(),
});

@MaterialGraph.typeRegistry.register({
    name: 'Struct',
    id: new AssetID('33963088-4557-4ed6-8955-9926b96614d6')
})
export class MaterialStructType<T = any> extends MaterialValueType<T> {
    structObj: any;
    structGlslName: string;

    constructor(structObj: any) {
        let name = 'struct(any)';

        if (structObj) {
            const structData = MaterialGraph.structRegistry.getRegistrationByItem(structObj);
            if (!structData) {
                throw new Error(`Struct ${structObj} not registered in StructRegistry`);
            }

            name = structData.info.glslName;
        }

        super({
            name: name ?? 'Struct',
            fieldClass: undefined,
            isScalar: false,
            isStruct: true
        });

        this.structObj = structObj;
        this.structGlslName = name;
    }

    getDefaultValue(): T {
        return null as T;
    }

    getter(value: Value<MaterialStructType<T>>): (() => T) {
        return () => value.data;
    }

    getGlslValue(value: Value<MaterialStructType<T>>): string {
        return `${value.data}`;
    }

    getGlslName(): string {
        return this.structGlslName;
    }

    getSchema(value: Value<MaterialStructType<T>>) {
        return i32({ defaultValue: value.data as unknown as number });
    }

    canAccept(other: ValueType): boolean {
        return this.constructor === other.constructor &&
            (
                this.structObj === (other as MaterialStructType<unknown>).structObj
                || (!this.structObj || !(other as MaterialStructType<unknown>).structObj)
            );
    }

    equalsStrict(other: ValueType): boolean {
        return this.constructor === other.constructor &&
            this.structObj === (other as MaterialStructType<unknown>).structObj;
    }

    serializeValue(value: Value<MaterialStructType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialStructType> {
        return new Value({type: this as MaterialStructType, data: data as T});
    }

    serialize() {
        return {
            id: MaterialGraph.structRegistry.getId(this.structObj)?.toString(),
        }
    }

    static async deserialize(data: unknown): Promise<any[]> {
        const parsed = SerializeMaterialStructTypeSchema.parse(data);

        return parsed.id ? [MaterialGraph.structRegistry.getById(parsed.id)] : [];
    }

    clone() {
        return new MaterialStructType<T>(this.structObj);
    }
}

export function structOf<T>(structObj?: any) {
    return new MaterialStructType<T>(structObj);
}
