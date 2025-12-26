import type {ConstructorType} from "../../types";
import type {UIPropertyListNode} from "../ui/types";
import {findEditorPropertiesInConstructorPrototypeChain, findEditorPropertiesInPrototypeChain} from "./builder";

export const EDITOR_PROPERTIES = '__EDITOR_PROPERTIES' as const;

export function EDITOR_PROPERTIES_FOR(ctorName: string) {
    return EDITOR_PROPERTIES + '_' + ctorName;
}

export type EditorPropertiesFactory<T> = (obj: T) => EditorProperties<T>;

export interface EditorPropertyTypeCreateUIOptions<T> {
    // onChange receives a new value of the property's type.
    onChange(newValue: T): void;

    id: string;
    value: T | (() => T);
    object: T;
    label: string;
    key: string;
    type: EditorPropertyType<T>
}

export interface EditorPropertyType<T> {
    createUI(options: EditorPropertyTypeCreateUIOptions<T>): UIPropertyListNode;
}

export type EditorPropertyData<T> = {
    [P in Extract<keyof T, string>]: {
        name: string;
        key: P;
        type: EditorPropertyType<T[P]>
    };
}[Extract<keyof T, string>];

export interface EditorProperties<T> {
    name?: string;
    properties?: EditorPropertyData<T>[];
    createUI?: (obj: T, heading: string, onChange?: (obj: T) => void) => UIPropertyListNode;

    createFieldWidget?(obj: T, list: UIPropertyList, onChange?: (obj: T) => void): UIWidget;
}

export function hasEditorSupport<T extends object>(object: T) {
    return findEditorPropertiesInPrototypeChain(object) !== null;
}

export function constructorHasEditorSupport<T extends object>(ctor: ConstructorType<T>): ctor is ConstructorType<T> & {
    [EDITOR_PROPERTIES]: EditorPropertiesFactory<T>;
} {
    return findEditorPropertiesInConstructorPrototypeChain(ctor) !== null;
}

