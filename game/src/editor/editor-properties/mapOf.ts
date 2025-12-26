import type {EditorPropertyType} from './EditorProperties';
import {EditorPropertyTypeImpl} from './EditorPropertyTypeImpl';

export class MapOfType<V> extends EditorPropertyTypeImpl<Record<string, V>> {
    valueType: EditorPropertyType<V>;

    constructor(valueType: EditorPropertyType<V>) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });
            item.children.push(new UIText({
                text: 'TODO: Map UI not implemented'
            }));
            return item;
        });
        this.valueType = valueType;
    }
}

export function mapOf<V>(valueType: EditorPropertyType<V>): EditorPropertyType<Record<string, V>> {
    return new MapOfType(valueType);
}
