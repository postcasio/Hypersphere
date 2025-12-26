import type { EditorPropertyType } from './EditorProperties';
import { EditorPropertyTypeImpl } from './EditorPropertyTypeImpl';
import type {StructSchema, StructInstance, FieldMap} from '../../StructDesc';
import { UIPropertyListNodeContainer } from '../ui/UIPropertyListNodeContainer';
import type {UIFieldType, UIPropertyListNode} from '../ui/types';
import { getFieldWidgetFromObject } from './builder';

// Create a UI tree for a StructSchema-backed instance (StructInstance<T>). This
// will recursively build UIPropertyList / UIPropertyItem nodes for struct fields.
export class InstanceOfSchemaType<F extends FieldMap> extends EditorPropertyTypeImpl<StructInstance<F>> {
    constructor(private schema: StructSchema<F>) {
        super((options) => {
            const container = new UIPropertyListNodeContainer();

            // Top-level property list for the struct
            const topList = new UIPropertyList({
                id: new UIID(options.id),
                heading: options.label,
                expanded: true
            });

            container.children.push(topList);

            const buildForSchema = (schema: StructSchema<any>, obj: any, idPrefix: string, onChange?: (o: any) => void): UIPropertyListNode => {
                const list = new UIPropertyList({
                    id: new UIID(idPrefix),
                    heading: options.label || idPrefix,
                    expanded: true
                });

                for (const key of schema.order) {
                    const fieldSchema = schema.fields[key];
                    const fieldId = `${idPrefix}.property.${String(key)}`;
                    const item = new UIPropertyItem({
                        id: new UIID(fieldId),
                        label: String(key)
                    });

                    const value = obj[key];

                    // Try to use existing editor support / field widget if available
                    const fieldWidget: UIFieldType<any> | undefined = typeof value === 'object' && value !== null ? getFieldWidgetFromObject(value, list as any) : undefined ;
                    if (fieldWidget) {
                        // Wire up change handling to propagate to parent struct
                        const origOnChange = fieldWidget.onChange;
                        fieldWidget.onChange = (nv: any) => {
                            if (origOnChange) origOnChange.call(fieldWidget, nv);
                            onChange?.(obj);
                            options.onChange(obj);
                        };

                        // Ensure the widget value getter returns current field value
                        (fieldWidget as any).value = () => obj[key];

                        item.children.push(fieldWidget as any);
                        list.children.push(item);
                        continue;
                    }

                    // If this field is itself a nested StructSchema, recurse
                    if (fieldSchema instanceof (Object.getPrototypeOf(schema).constructor) /* placeholder to satisfy TS */) {
                        // This check isn't reliable in JS/TS at runtime; use duck-typing
                    }

                    // Detect StructSchema by checking for 'kind' === 'struct'
                    if ((fieldSchema as any)?.kind === 'struct') {
                        // Build nested list recursively
                        const nestedNode = buildForSchema(fieldSchema as StructSchema<any>, value, `${fieldId}.struct`, (newVal) => {
                            obj[key] = newVal;
                            onChange?.(obj);
                            options.onChange(obj);
                        });
                        item.children.push(nestedNode);
                        list.children.push(item);
                        continue;
                    }

                    // Arrays / primitives / others: fallback UI showing a simple field widget where possible
                    if ((fieldSchema as any)?.kind === 'array') {
                        // Minimal support: show a placeholder with element count
                        item.children.push(new UIText({ text: `Array[${(fieldSchema as any).length}]` }));
                        list.children.push(item);
                        continue;
                    }

                    if ((fieldSchema as any)?.kind === 'primitive' || (fieldSchema as any)?.kind === 'composite') {
                        // Primitive/composite: choose a simple field
                        // Prefer numeric / boolean editors based on label
                        const labelName = (fieldSchema as any).label as string | undefined;
                        if (labelName?.startsWith('f')) {
                            item.children.push(new UIFloatField({
                                id: `${fieldId}.field`,
                                drag: true,
                                value: () => obj[key],
                                onChange: (nv: any) => {
                                    obj[key] = nv;
                                    onChange?.(obj);
                                    options.onChange(obj);
                                }
                            } as any));
                        } else if (labelName === 'bool') {
                            item.children.push(new UICheckbox({
                                id: `${fieldId}.field`,
                                value: () => obj[key],
                                onChange: (nv: any) => {
                                    obj[key] = nv;
                                    onChange?.(obj);
                                    options.onChange(obj);
                                }
                            } as any));
                        } else {
                            // integers / others -> UIIntField
                            item.children.push(new UIIntField({
                                id: `${fieldId}.field`,
                                value: () => obj[key],
                                onChange: (nv: any) => {
                                    obj[key] = nv;
                                    onChange?.(obj);
                                    options.onChange(obj);
                                }
                            } as any));
                        }

                        list.children.push(item);
                        continue;
                    }

                    // Fallback: show textual representation
                    item.children.push(new UIText({ text: String(value) }));
                    list.children.push(item);
                }

                return list;
            };

            const node = buildForSchema(this.schema, options.object, options.id, () => {
                options.onChange(options.object);
            });

            container.children.push(node);

            return container;
        });
    }
}

export function instanceOfSchema<F extends Record<string, any>>(schema: StructSchema<F>): EditorPropertyType<StructInstance<F>> {
    return new InstanceOfSchemaType<F>(schema);
}

