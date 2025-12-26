import type {UIPropertyListNode} from "../ui/types";
import type {ConstructorType} from "../../types";
import {EDITOR_PROPERTIES_FOR, type EditorPropertiesFactory, type EditorPropertyData} from "./EditorProperties";

export function getFieldWidgetFromObject<T extends object>(
    object: T,
    list: UIPropertyList
): UIWidget | undefined {
    return getFieldWidgetFromEditorSupport(
        findEditorPropertiesInPrototypeChain(object)!,
        object,
        list
    );
}

export function getFieldWidgetFromEditorSupport<T>(
    editorProperties: EditorPropertiesFactory<T>,
    object: T,
    list: UIPropertyList
): UIWidget | undefined {
    const editorProps = editorProperties(object);

    return editorProps.createFieldWidget?.(object, list) ?? undefined;
}

export function findEditorPropertiesInConstructorPrototypeChain<T extends object>(
    ctor: ConstructorType<T>
): EditorPropertiesFactory<T> | null {
    let proto = ctor;
    while (proto) {
        if (Object.hasOwn(proto, EDITOR_PROPERTIES_FOR(proto.name))) {
            return proto[EDITOR_PROPERTIES_FOR(proto.name) as keyof typeof proto] as EditorPropertiesFactory<T>;
        }
        proto = Object.getPrototypeOf(proto);
    }
    return null;
}

export function findEditorPropertiesInPrototypeChain<T extends object>(
    object: T
): EditorPropertiesFactory<T> | null {
    let proto = object;
    while (proto) {
        if (Object.hasOwn(proto.constructor, EDITOR_PROPERTIES_FOR(proto.constructor.name))) {
            return proto.constructor[EDITOR_PROPERTIES_FOR(proto.constructor.name) as keyof typeof proto.constructor] as EditorPropertiesFactory<T>;
        }
        proto = Object.getPrototypeOf(proto);
    }
    return null;
}

export function buildPropertyListFromObject<T extends object>(
    {object, id, heading, skipCreateUI = false, onChange = undefined}: {
        object: T,
        id: string,
        heading: string,
        skipCreateUI?: boolean,
        onChange?: (newValue: T) => void
    }
): UIPropertyListNode {
    return buildPropertyListFromEditorSupport(
        {
            editorProperties: findEditorPropertiesInPrototypeChain(object)!,
            object,
            id,
            heading,
            skipCreateUI,
            onChange
        }
    );
}

export function populatePropertyListFromEditorPropertyData<T>({properties, object, propertyList, id, onChange}: {
    properties: EditorPropertyData<T>[],
    object: T,
    propertyList: UIPropertyList,
    id: string,
    onChange?: (newValue: T) => void
}) {
    for (const prop of properties) {
        const dataValue = typeof object[prop.key] === 'object'
            ? object[prop.key]
            : (() => object[prop.key]);

        propertyList.children.push(prop.type.createUI({
            id: `${id}.property.${prop.key}`,
            key: prop.key,
            value: dataValue,
            object: object[prop.key],
            label: prop.name,
            type: prop.type,
            onChange: (newValue: any) => {
                (object as any)[prop.key] = newValue;
                onChange?.(object);
            },

        }));
    }
}

// New helper: build a UIPropertyList from any object that implements EditorSupport
export function buildPropertyListFromEditorSupport<T>(
    {editorProperties, object, id, heading, skipCreateUI = false, onChange = undefined}: {
        editorProperties: EditorPropertiesFactory<T>,
        object: T,
        id: string,
        heading: string,
        skipCreateUI?: boolean,
        onChange?: (newValue: T) => void
    }
): UIPropertyListNode {

    const editorProps = editorProperties(object);

    // If the editor support provides a custom createUI, defer to it
    if (!skipCreateUI && editorProps.createUI) {
        return editorProps.createUI(object, heading, onChange);
    }

    const propertyList = new UIPropertyList({
        id: new UIID(id),
        heading: heading
    });

    const properties = editorProps.properties ?? [];

    populatePropertyListFromEditorPropertyData({
        properties: properties,
        object: object,
        propertyList: propertyList,
        id: id,
        onChange
    });

    propertyList.fieldWidget = editorProps.createFieldWidget?.(object, propertyList);

    return propertyList;
}