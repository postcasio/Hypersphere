import type {ValueType} from "./ValueType";

export type ValueData<T extends ValueType<any>> = T extends ValueType<infer U> ? U : never;

export interface ValueOptions<T extends ValueType<any>> {
    type: T;
    data?: ValueData<T>;
}

export class Value<T extends ValueType<any>> {
    type: T;
    data: ValueData<T>;

    constructor(options: ValueOptions<T>) {
        this.type = options.type;
        this.data = options.data === undefined ? this.type.getDefaultValue() : options.data;
    }
}