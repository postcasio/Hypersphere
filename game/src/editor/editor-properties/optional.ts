import type { EditorPropertyType } from './EditorProperties';
import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

export class OptionalType<T> extends EditorPropertyTypeImpl<T | null> {
    inner: EditorPropertyType<T>;

    constructor(inner: EditorPropertyType<T>) {
        super((options) => {
            const item = new UIPropertyList({
                id: new UIID(options.id),
                heading: options.label || '',
                fieldWidget: new UICheckbox({ id: `${options.id}.hasValue`, label: 'Has value' })
            });

            if (options.object) {
                item.children.push(
                    inner.createUI({
                        id: `${options.id}.optionalValue`,
                        label: 'Value',
                        key: options.key,
                        object: options.object,
                        type: inner,
                        value: options.value as T,
                        onChange(newVal) {
                            options.onChange(newVal);
                        }
                    })
                );
            }

            return item;
        });

        this.inner = inner;
    }
}

export function optional<T>(inner: EditorPropertyType<T>): EditorPropertyTypeImpl<T> {
    return new OptionalType(inner);
}
