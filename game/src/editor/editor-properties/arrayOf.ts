import type { EditorPropertyType } from './EditorProperties';
import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

export class ArrayOfType<T> extends EditorPropertyTypeImpl<T[]> {
    constructor(itemType: EditorPropertyType<T>) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });
            item.children.push(new UIText({
                text: 'TODO: Array UI not implemented'
            }));
            return item;
        });
    }
}

export function arrayOf<T>(itemType: EditorPropertyType<T>): EditorPropertyType<T[]> {
    return new ArrayOfType(itemType);
}
