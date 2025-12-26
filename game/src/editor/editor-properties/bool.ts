import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

export class BoolType extends EditorPropertyTypeImpl<boolean> {
    constructor() {
        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });
            item.children.push(new UICheckbox({
                id: options.key,
                onChange: options.onChange,
                checked: options.value
            }));
            return item;
        });
    }
}

export function bool() {
    return new BoolType();
}

