import {ValueType, type ValueTypeOptions} from "../../editor/node-graph/ValueType";
import type {UIFieldConstructorType} from "../../editor/ui/types";

export interface HypergraphTypeOptions<T = any, F extends UIFieldConstructorType<T> | null = UIFieldConstructorType<T> | null> extends ValueTypeOptions<F> {
    isExecute?: boolean;
    isAny?: boolean;
}

export abstract class HypergraphType<T = any, F extends UIFieldConstructorType<T> | null = UIFieldConstructorType<T> | null> extends ValueType<T, F> {
    isExecute: boolean;
    isAny: boolean;

    protected constructor(options: HypergraphTypeOptions<T, F>) {
        super(options);

        this.isExecute = options.isExecute ?? false;
        this.isAny = options.isAny ?? false;
    }

    getExtendedType(baseType: HypergraphType): HypergraphType | null {
        return this.clone() as HypergraphType;
    }
}