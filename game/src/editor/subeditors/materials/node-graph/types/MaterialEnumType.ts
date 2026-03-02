import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import type {ConstructorType} from "../../../../../types";
import type {ValueType} from "../../../../node-graph/ValueType";
import {i32} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets";
import z from "zod";

export const SerializeMaterialEnumTypeSchema = z.object({
    id: z.string().transform(id => new AssetID(id)).optional(),
});

@MaterialGraph.typeRegistry.register({
    name: 'Enum',
    id: new AssetID('0d4afcfc-060b-4fba-b63d-9053aee8be6a')
})
export class MaterialEnumType<T = any> extends MaterialValueType<T, ConstructorType<UISelectField<T>>> {
    enumObj: any;

    constructor(enumObj: any) {
        const options: Array<[T, string]> = [];

        let name = 'enum(any)';

        if (enumObj) {
            const enumData = MaterialGraph.enumRegistry.getRegistrationByItem(enumObj);
            if (!enumData) {
                throw new Error(`Enum ${enumObj} not registered in EnumRegistry`);
            }
            name = enumData.info.name ?? 'enum';
            const labels = enumData.info.labels;

            let i = 0;
            for (const key of Object.keys(enumObj)) {
                if (!/^\d+$/.test(key)) {
                    const label = (labels && labels[i]) ? labels[i] : key;
                    options.push([enumObj[key], label ?? key]);
                    i++;
                }
            }
        }

        super({
            name: name ?? 'enum',
            fieldClass: UISelectField,
            withOptions: {
                options
            },
            isScalar: true,
        });

        this.enumObj = enumObj;
    }

    getDefaultValue(): T {
        return null as T;
    }

    getter(value: Value<MaterialEnumType<T>>): (() => T) {
        return () => value.data;
    }

    getGlslValue(value: Value<MaterialEnumType<T>>): string {
        return `${value.data}`;
    }

    getSchema(value: Value<MaterialEnumType<T>>) {
        return i32({ defaultValue: value.data as unknown as number });
    }

    canAccept(other: ValueType): boolean {
        return this.constructor === other.constructor &&
            (
                this.enumObj === (other as MaterialEnumType<unknown>).enumObj
                || (!this.enumObj || !(other as MaterialEnumType<unknown>).enumObj)
            );
    }

    serializeValue(value: Value<MaterialEnumType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialEnumType> {
        return new Value({type: this as MaterialEnumType, data: data as T});
    }

    serialize() {
        return {
            id: MaterialGraph.enumRegistry.getId(this.enumObj)?.toString(),
        }
    }

    static async deserialize(data: unknown): Promise<any[]> {
        const parsed = SerializeMaterialEnumTypeSchema.parse(data);

        return parsed.id ? [MaterialGraph.enumRegistry.getById(parsed.id)] : [];
    }

    clone() {
        return new MaterialEnumType(this.enumObj);
    }
}

export function enumOf<T>(enumObj?: any) {
    return new MaterialEnumType<T>(enumObj);
}
