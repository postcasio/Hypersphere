import type {Value} from "./Value";
import type {UIFieldConstructorType} from "../ui/types";
import type {Color} from "../../Color";
import type {ConstructorType} from "../../types";
import type {GraphTypeConfigurationModalInfo} from "./GraphTypeConfigurationModal";
import type {ModalContainer} from "../Modal";

export interface ValueTypeOptions<F extends UIFieldConstructorType<any> | null = UIFieldConstructorType<any> | null> {
    name?: string,
    glslName?: string;
    fieldClass?: F;
    pinColor?: Color;
    multiInput?: boolean;
    // If F is a constructor whose first parameter is some Options type O,
    // then withOptions should be Partial<O>; otherwise it's never.
    withOptions?: F extends new (opts: infer O, ...args: any[]) => any ? Partial<O> : never;
}

export abstract class ValueType<T = any, F extends UIFieldConstructorType<T> | null = UIFieldConstructorType<T> | null> {
    fieldClass?: F;
    name: string;
    pinColor?: Color;
    withOptions?: F extends new (opts: infer O, ...args: any[]) => any ? Partial<O> : never;
    options: ValueTypeOptions<F> = {};
    multiInput: boolean = false;

    constructor(options: ValueTypeOptions<F>) {
        this.fieldClass = options.fieldClass;
        this.name = options.name ?? this.constructor.name.replace(/Type$/, "");
        this.pinColor = options.pinColor;
        this.withOptions = options.withOptions;
        this.options = options;
        this.multiInput = options.multiInput ?? false;
    }

    abstract getDefaultValue(): T;

    abstract getter(value: Value<ValueType<T>>): T | (() => T);

    abstract serializeValue(value: Value<ValueType<T>>): any;
    abstract deserializeValue(data: unknown): Value<ValueType<T>>;

    serialize(): Record<string, any> {
        return {};
    }

    static async deserialize(data: unknown): Promise<any[]> {
        return [];
    }

    /**
     * Checks if this type can accept another type.
     * i.e., a Struct<any> could accept Struct<Other>, but not Number.
     * The type will still be replaced on connect unless equalsStrict also returns true.
     * @param other
     */
    canAccept(other: ValueType): boolean {
        return this.constructor === other.constructor;
    }

    /**
     * Checks if this type is exactly equal to another type.
     * If this returns false, an incoming attribute's type will overwrite this one.
     * @param other
     */
    equalsStrict(other: ValueType): boolean {
        return this.canAccept(other);
    }

    abstract clone(): ThisType<ValueType>;

    getConfigurationModal(id: string, container: ModalContainer): GraphTypeConfigurationModalInfo | null {
        return null;
    }

    validate() {
        return true;
    }
}