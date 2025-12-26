import {ValueType, type ValueTypeOptions} from "../../../../node-graph/ValueType";
import type {UIFieldConstructorType} from "../../../../ui/types";
import type {Value} from "../../../../node-graph/Value";
import type {Schema} from "../../../../../StructDesc";

export interface MaterialValueTypeOptions<T = any, F extends UIFieldConstructorType<T> | null = UIFieldConstructorType<T> | null> extends ValueTypeOptions<F> {
    glslName?: string;
    isScalar?: boolean;
    isVector?: boolean;
    isMatrix?: boolean;
    isStruct?: boolean;
    vectorComponents?: string[];
    componentType?: MaterialValueType;
}
export abstract class MaterialValueType<T = any, F extends UIFieldConstructorType<T> | null = UIFieldConstructorType<T> | null> extends ValueType<T, F> {
    glslName: string;
    isScalar: boolean;
    isVector: boolean;
    isMatrix: boolean;
    isStruct: boolean;
    vectorComponents: string[];
    componentType?: MaterialValueType;

    constructor(options: MaterialValueTypeOptions<T, F>) {
        super(options);

        this.glslName = options.glslName ?? this.name;
        this.isScalar = options.isScalar ?? true;
        this.isVector = options.isVector ?? false;
        this.isMatrix = options.isMatrix ?? false;
        this.isStruct = options.isStruct ?? false;
        this.vectorComponents = options.vectorComponents ?? [];
        this.componentType = options.componentType;
    }

    abstract getGlslValue(value: Value<MaterialValueType>): string;

    abstract getSchema(value: Value<MaterialValueType>): Schema;


    getGlslName(): string {
        return this.glslName;
    }
}