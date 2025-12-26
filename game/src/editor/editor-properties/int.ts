import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

export interface IntOptions {
    readOnly?: boolean;
}

export class IntType extends EditorPropertyTypeImpl<number> {
    constructor(typeOptions: IntOptions = { readOnly: false }) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });
            item.children.push(new UIIntField({
                id: options.key,
                onChange: options.onChange,
                value: options.value,
                readOnly: typeOptions.readOnly || false
            }));
            return item;
        });
    }
}

// Lowercase convenience factory matching requested API — construct a new instance.
export function int(options?: IntOptions) {
    return new IntType(options);
}
