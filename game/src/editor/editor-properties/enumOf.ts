import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';

// EnumType: renders a UISelect with one option per enum member.
// Note: we expose a factory named `enumOf` because `enum` is a reserved word in TypeScript/JavaScript.
export class EnumType<T> extends EditorPropertyTypeImpl<T> {
    constructor(enumObj: any) {
        // Precompute names/values for the enum (skip numeric reverse-mapping keys).
        const names: string[] = [];
        const values: any[] = [];
        for (const key of Object.keys(enumObj)) {
            // TypeScript numeric enums create reverse mappings where numeric keys exist; skip those.
            if (!/^\d+$/.test(key)) {
                names.push(key);
                values.push(enumObj[key]);
            }
        }

        super((options) => {
            const item = new UIPropertyItem({
                id: new UIID(options.id),
                label: options.label || ''
            });

            // Determine selected index from initialValue
            let selectedIndex = values.findIndex(v => v === options.value);
            if (selectedIndex < 0) selectedIndex = 0;

            const select = new UISelectField({
                id: options.key,
                options: names.slice(),
                selectedIndex,
                onChangeIndex: (idx: number) => {
                    const val = values[idx] ?? values[0];
                    options.onChange(val);
                }
            });

            item.children.push(select);
            return item;
        });
    }
}

export function enumOf<T>(enumObj: any) {
    return new EnumType<T>(enumObj);
}

