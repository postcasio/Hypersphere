import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    type EditorPropertiesFactory,
    type EditorPropertyType
} from "./EditorProperties";
import {float} from "./float";
import {int} from "./int";
import type {ConstructorType} from "../../types";
import type {UIPropertyListNode} from "../ui/types";

type UIVecField =
    UIVec2Field
    | UIVec3Field
    | UIVec4Field
    | UIIVec2Field
    | UIIVec3Field
    | UIIVec4Field
    | UIUVec2Field
    | UIUVec3Field
    | UIUVec4Field
    | UIQuatField;

export function applyBuiltinEditorProperties() {
    const vectorClasses:
        {
            ctor: ConstructorType<Vec2 | Vec3 | Vec4 | IVec2 | IVec3 | IVec4 | UVec2 | UVec3 | UVec4 | Quat>,
            components: ('x' | 'y' | 'z' | 'w')[],
            componentType: EditorPropertyType<unknown>,
            uiComponent: ConstructorType<UIVecField>,
            componentUiComponent: ConstructorType<UIWidget>
        }[] = [
        {
            ctor: Vec2,
            components: ['x', 'y'] as const,
            componentType: float(),
            uiComponent: UIVec2Field,
            componentUiComponent: UIFloatField
        },
        {
            ctor: Vec3,
            components: ['x', 'y', 'z'],
            componentType: float(),
            uiComponent: UIVec3Field,
            componentUiComponent: UIFloatField
        },
        {
            ctor: Vec4,
            components: ['x', 'y', 'z', 'w'],
            componentType: float(),
            uiComponent: UIVec4Field,
            componentUiComponent: UIFloatField
        },
        {
            ctor: IVec2,
            components: ['x', 'y'],
            componentType: int(),
            uiComponent: UIIVec2Field,
            componentUiComponent: UIIntField
        },
        {
            ctor: IVec3,
            components: ['x', 'y', 'z'],
            componentType: int(),
            uiComponent: UIIVec3Field,
            componentUiComponent: UIIntField
        },
        {
            ctor: IVec4,
            components: ['x', 'y', 'z', 'w'],
            componentType: int(),
            uiComponent: UIIVec4Field,
            componentUiComponent: UIIntField
        },
        {
            ctor: UVec2,
            components: ['x', 'y'],
            componentType: int(),
            uiComponent: UIUVec2Field,
            componentUiComponent: UIIntField
        },
        {
            ctor: UVec3,
            components: ['x', 'y', 'z'],
            componentType: int(),
            uiComponent: UIUVec3Field,
            componentUiComponent: UIIntField
        },
        {
            ctor: UVec4,
            components: ['x', 'y', 'z', 'w'],
            componentType: int(),
            uiComponent: UIUVec4Field,
            componentUiComponent: UIIntField
        },
        {
            ctor: Quat,
            components: ['x', 'y', 'z', 'w'],
            componentType: float(),
            uiComponent: UIQuatField,
            componentUiComponent: UIFloatField
        },
    ];

    function setBuiltinProperties<T>(ctor: ConstructorType<T>, propertiesFn: EditorPropertiesFactory<T>) {
        (ctor as any)[EDITOR_PROPERTIES_FOR(ctor.name)] = propertiesFn;
    }

    vectorClasses.forEach(vectorClass => {
        setBuiltinProperties(vectorClass.ctor, (obj: InstanceType<typeof vectorClass.ctor>): EditorProperties<InstanceType<typeof vectorClass.ctor>> => {
            return {
                name: vectorClass.ctor.name,
                createFieldWidget(obj: InstanceType<typeof vectorClass.ctor>, list: UIPropertyList, onChange?: (obj: InstanceType<typeof vectorClass.ctor>) => void): UIWidget {
                    return new vectorClass.uiComponent({
                        id: `${vectorClass.ctor.name}.FieldWidget`,
                        value: obj,
                        drag: true,
                        onChange: (newValue: InstanceType<typeof vectorClass.ctor>) => {
                            obj.set(newValue as any);
                            onChange?.(obj);
                        }
                    });
                },
                createUI(obj: InstanceType<typeof vectorClass.ctor>, heading: string, onChange?: (obj: InstanceType<typeof vectorClass.ctor>) => void): UIPropertyListNode {
                    const list = new UIPropertyList({
                        id: new UIID(`${vectorClass.ctor.name}.PropertyList.${heading}`),
                        heading,
                        expanded: true
                    });
                    list.fieldWidget = this.createFieldWidget?.(obj, list, onChange);

                    for (const component of vectorClass.components) {
                        const item = new UIPropertyItem({
                            id: new UIID(`${vectorClass.ctor.name}.PropertyList.${heading}.PropertyItem.${component}`),
                            label: component.toUpperCase()
                        });
                        item.children.push(new vectorClass.componentUiComponent({
                            id: `${vectorClass.ctor.name}.${component}`,
                            value: () => (obj as any)[component],
                            drag: true,
                            onChange: (newValue: number) => {
                                (obj as any)[component] = newValue;
                                onChange?.(obj);
                            }
                        }));
                        list.children.push(item);
                    }

                    return list;
                }
            };
        });
    });
}