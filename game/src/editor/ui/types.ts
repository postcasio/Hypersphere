import type {UIPropertyListNodeContainer} from "./UIPropertyListNodeContainer";

export type UIPropertyListNode = UIPropertyItem | UIPropertyList | UIPropertyListNodeContainer;

export interface UIFieldType<T> extends UIWidget {
    value?: T | (() => T);
    onChange?: (newValue: T) => void;
    // constructor: UIFieldConstructorType<T>;
}

export interface UIFieldConstructorType<T> {
    new (options: {
        id: string;
        value?: T | (() => T);
        width?: number;
        onChange?: (newValue: T) => void;
    }): UIFieldType<T>;
}