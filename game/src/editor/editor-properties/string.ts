import {EditorPropertyTypeImpl} from './EditorPropertyTypeImpl';

export interface StringOptions {
    readOnly: boolean;
}

export class StringType extends EditorPropertyTypeImpl<string> {
    constructor(typeOptions: StringOptions = { readOnly: false }) {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });

            item.children.push(new UITextField({
                    id: options.key,
                    onChange: options.onChange,
                    value: options.value,
                    readOnly: typeOptions.readOnly || false
                })
            );

            return item;
            
        });
    }
}

// Lowercase convenience factory matching requested API — construct a new instance.
export function string(options?: StringOptions) {
    return new StringType(options);
}
