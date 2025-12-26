import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

export interface FloatOptions {
    readOnly?: boolean;
}

export class FloatType extends EditorPropertyTypeImpl<number> {
    constructor(typeOptions: FloatOptions = { readOnly: false }) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });
            item.children.push(new UIFloatField({
                id: options.key,
                drag: true,
                onChange: options.onChange,
                value: options.value,
                readOnly: typeOptions.readOnly || false
            }));
            return item;
        });
    }
}

export function float(options?: FloatOptions) {
    return new FloatType(options);
}
