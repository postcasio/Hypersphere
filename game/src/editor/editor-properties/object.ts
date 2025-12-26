import type { EditorPropertyType } from './EditorProperties';
import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

export class ObjectType<T> extends EditorPropertyTypeImpl<T> {
    schema: { [K in keyof T]: EditorPropertyType<T[K]> };

    constructor(schema: { [K in keyof T]: EditorPropertyType<T[K]> }) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });
            item.children.push(new UIText({
                text: 'TODO: Object UI not implemented'
            }));
            return item;
        });
        this.schema = schema;
    }
}

export function object<T>(schema: { [K in keyof T]: EditorPropertyType<T[K]> }): EditorPropertyType<T> {
    return new ObjectType<T>(schema);
}
