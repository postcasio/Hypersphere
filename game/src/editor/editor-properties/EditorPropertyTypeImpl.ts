import type { EditorPropertyTypeCreateUIOptions, EditorPropertyType } from './EditorProperties';
import type {UIPropertyListNode} from "../ui/types";

// Minimal concrete implementation that delegates UI creation to a provided function.
export class EditorPropertyTypeImpl<T> implements EditorPropertyType<T> {
    constructor(private createUIFn: (options: EditorPropertyTypeCreateUIOptions<T>) => UIPropertyListNode) {}

    createUI(options: EditorPropertyTypeCreateUIOptions<T>): UIPropertyListNode {
        return this.createUIFn(options);
    }
}

// Factory for primitive / atomic types.
export function primitive<T>(createUIFn: (options: EditorPropertyTypeCreateUIOptions<T>) => UIPropertyListNode): EditorPropertyType<T> {
    return new EditorPropertyTypeImpl<T>(createUIFn);
}

