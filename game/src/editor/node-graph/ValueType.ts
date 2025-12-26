import type {Value} from "./Value";
import type {UIFieldConstructorType} from "../ui/types";
import type {Color} from "../../Color";

export interface ValueTypeOptions<F extends UIFieldConstructorType<any> | null = UIFieldConstructorType<any> | null> {
    name?: string,
    glslName?: string;
    fieldClass?: F;
    pinColor?: Color;
    // If F is a constructor whose first parameter is some Options type O,
    // then withOptions should be Partial<O>; otherwise it's never.
    withOptions?: F extends new (opts: infer O, ...args: any[]) => any ? Partial<O> : never;
}

export abstract class ValueType<T = any, F extends UIFieldConstructorType<T> | null = UIFieldConstructorType<T> | null> {
    fieldClass?: F;
    name: string;
    pinColor?: Color;
    withOptions?: F extends new (opts: infer O, ...args: any[]) => any ? Partial<O> : never;

    constructor(options: ValueTypeOptions<F>) {
        this.fieldClass = options.fieldClass;
        this.name = options.name ?? this.constructor.name.replace(/Type$/, "");
        this.pinColor = options.pinColor;
        this.withOptions = options.withOptions;
    }

    abstract getDefaultValue(): T;

    abstract getter(value: Value<ValueType<T>>): T | (() => T);

    abstract serializeValue(value: Value<ValueType<T>>): any;
    abstract deserializeValue(data: unknown): Value<ValueType<T>>;

    serialize(): Record<string, any> {
        return {};
    }

    static deserialize(data: unknown): any[] {
        return [];
    }

    canAccept(other: ValueType): boolean {
        return this.constructor === other.constructor;
    }

    equalsStrict(other: ValueType): boolean {
        return this.canAccept(other);
    }
}