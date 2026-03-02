import {MaterialValueType} from "./MaterialValueType";
import type {ValueType} from "../../../../node-graph/ValueType";
import {Value} from "../../../../node-graph/Value";
import {ArraySchema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";
import {AssetID} from "../../../../../assets";
import z from "zod";
import {deserializeType, SerializedTypeSchema, serializeType} from "../../../../node-graph/Serializer";

export const SerializeMaterialArrayTypeSchema = z.object({
    elementType: SerializedTypeSchema.optional(),
    /** Optional fixed length for the array type (UI + schema hint). */
    length: z.number().int().positive().optional(),
});

@MaterialGraph.typeRegistry.register({
    name: 'Array',
    id: new AssetID('61e481ba-27b2-482b-9eed-92480089ad06')
})
export class MaterialArrayType<TElement = any> extends MaterialValueType<TElement[]> {
    elementType?: MaterialValueType<TElement>;
    /** If set, indicates a fixed length array type (e.g. float[4]). */
    length?: number;

    constructor(elementType?: MaterialValueType<TElement>, length?: number) {
        super({
            name: `${elementType?.getGlslName?.() ?? elementType?.name ?? 'any'}[${length ? `${length}` : ''}]`,
            fieldClass: undefined,
            isScalar: false,
            isVector: false,
            isMatrix: false,
            isStruct: false,
        });

        this.elementType = elementType;
        this.length = length;
    }

    getDefaultValue(): TElement[] {
        return [];
    }

    getter(value: Value<MaterialArrayType<TElement>>): (() => TElement[]) {
        return () => value.data;
    }

    getGlslValue(value: Value<MaterialArrayType<TElement>>): string {
        // Arrays aren't generally representable as inline GLSL expressions in this graph.
        // Keep it predictable and debuggable.
        return `${value.data}`;
    }

    getGlslName(): string {
        // GLSL arrays require a size (e.g. float[4]) so this is used mostly as a UI label.
        return this.name;
    }

    getSchema(_value: Value<MaterialArrayType<TElement>>) {
        // Material arrays may optionally have a fixed length at the type level.
        // ArraySchema requires a concrete positive length, so we fall back to 1 when unspecified.
        const length = this.length ?? 1;

        // If the element type is unspecified, fall back to a simple scalar schema.
        const elementType = this.elementType ?? (new (MaterialValueType as any)({ name: 'any', isScalar: true }) as MaterialValueType<any>);

        const elementDefault = elementType.getDefaultValue?.() ?? null;
        const elementSchema = elementType.getSchema(new Value({
            type: elementType as any,
            data: elementDefault as any
        }));
        return new ArraySchema(elementSchema as any, length);
    }

    canAccept(other: ValueType): boolean {
        return this.constructor === other.constructor &&
            (
                this.elementType?.canAccept((other as MaterialArrayType<unknown>).elementType as any)
                || (!this.elementType || !(other as MaterialArrayType<unknown>).elementType)
            ) &&
            (
                this.length === undefined
                || (other as MaterialArrayType<unknown>).length === undefined
                || this.length === (other as MaterialArrayType<unknown>).length
            );
    }

    equalsStrict(other: ValueType): boolean {
        return this.constructor === other.constructor &&
            this.elementType?.equalsStrict((other as MaterialArrayType<unknown>).elementType as any) === true &&
            this.length === (other as MaterialArrayType<unknown>).length;
    }

    serializeValue(value: Value<MaterialArrayType>): any {
        return value.data;
    }

    deserializeValue(data: unknown): Value<MaterialArrayType> {
        return new Value({ type: this as MaterialArrayType, data: data as any });
    }

    serialize() {
        return {
            elementType: this.elementType ? serializeType(this.elementType, MaterialGraph.typeRegistry) : undefined,
            length: this.length,
        };
    }

    static async deserialize(data: unknown): Promise<any[]> {
        const parsed = SerializeMaterialArrayTypeSchema.parse(data);
        const elementType = parsed.elementType ? await deserializeType(parsed.elementType, MaterialGraph.typeRegistry) : undefined;
        const length = parsed.length;
        return [elementType, length].filter(v => v !== undefined);
    }

    clone() {
        return new MaterialArrayType(
            this.elementType ? this.elementType.clone() as MaterialValueType<TElement> : undefined,
            this.length
        );
    }
}

export function arrayOf<TElement = any>(elementType?: MaterialValueType<TElement>, length?: number) {
    return new MaterialArrayType<TElement>(elementType, length);
}
