import type {Node} from "./Node";
import type {GraphId} from "./Graph";
import type {ValueType} from "./ValueType";
import {Value, type ValueData} from "./Value";
import {Color} from "../../Color";
import type {UIFieldType} from "../ui/types";
import {UIGraphTypeSelectField} from "../ui/UIGraphTypeSelectField";

export type AttributeValueType<T extends Attribute> = T extends Attribute<infer U> ? U : never;
export type AttributeValidTypes<T extends Attribute> = T extends Attribute<ValueType, infer U> ? U : never;

export enum AttributeIO {
    Input,
    Output,
    Static
}

const ioTypeMap = {
    [AttributeIO.Input]: UIAttributeIOType.Input,
    [AttributeIO.Output]: UIAttributeIOType.Output,
    [AttributeIO.Static]: UIAttributeIOType.Static
} as const;

export interface AttributeOptions<T extends Attribute> {
    id?: GraphId;
    node: Node<T>;
    ioType: AttributeIO;
    type: AttributeValueType<T>;
    validTypes?: AttributeValidTypes<T>;
    title?: string;
    titleWidget?: UIWidget;
    value: ValueData<AttributeValueType<T>>;
    isParameterizable?: boolean;
    onTypeChange?: (newType: AttributeValueType<T>) => void;
    isModifiable?: boolean;
    onChange?: (newValue: ValueData<AttributeValueType<T>>) => void;
    fieldOnly?: boolean;
    configurableType?: boolean;
}

export abstract class Attribute<T extends ValueType = ValueType, U extends ValueType[] = ValueType[]> {
    widget!: UIAttribute;
    fieldWidget?: UIFieldType<ValueData<T>>;

    id: GraphId;
    node: Node<Attribute<T, U>>;
    ioType: AttributeIO;
    type: T;
    validTypes: U;
    value: Value<T>;
    title: string;
    titleWidget?: UIWidget;
    isParameterizable: boolean = false;
    isParameterized: boolean = false;
    parameterName?: string;
    isModifiable: boolean = true;
    typeSelectField?: UIGraphTypeSelectField;
    typeLabel?: UIText;
    fieldOnly: boolean = false;
    deleted: boolean = false;
    configurableType: boolean = false;

    onTypeChange?: (newType: ValueType) => void;
    onChange?: (newValue: ValueData<T>) => void; // NEW: user-provided callback when field value changes

    protected constructor(options: AttributeOptions<Attribute<T, U>>) {
        this.node = options.node;
        this.id = options.id ?? this.node.graph.createId();
        this.ioType = options.ioType;
        this.type = options.type;
        this.validTypes = options.validTypes ?? ([] as unknown as U);
        this.value = options.value;
        this.isParameterizable = options.isParameterizable ?? false;
        this.onTypeChange = options.onTypeChange as ((newType: ValueType) => void) | undefined;
        this.onChange = options.onChange as ((newValue: any) => void) | undefined;
        this.title = options.title ?? this.constructor.name;
        this.titleWidget = options.titleWidget;
        this.isModifiable = options.isModifiable ?? true;
        this.fieldOnly = options.fieldOnly ?? false;
        this.configurableType = options.configurableType ?? true;
    }

    setParameter(isParameter: boolean, parameterName?: string) {
        this.isParameterized = isParameter;
        this.parameterName = parameterName;

        this.node.updateAttributeWidget(this);
    }

    createWidget(): UIWidget {
        const children: UIWidget[] = [];

        const hideWidget = (this.ioType == AttributeIO.Input && this.node.graph.isAttributeConnected(this)) || !this.isModifiable;
        const hideTypeChangeWidget = (this.ioType == AttributeIO.Input && this.node.graph.isAttributeConnected(this));

        if (!this.fieldOnly) {
            children.push(
                this.titleWidget ?? new UIText({text: this.title, alignToFrame: true}),
                new UISameLine()
            );

            if (!hideWidget && this.isParameterizable) {
                children.push(new UIButton({
                    id: this.id + "_parameterize",
                    label: UIIcon.Tune,
                    active: this.isParameterized,
                    onClick: () => {
                        this.setParameter(!this.isParameterized, this.parameterName ?? this.title);
                    }
                }), new UISameLine());
            }

            if (!hideTypeChangeWidget && this.validTypes.length > 1) {
                // Build types array - prepend current type if not found in validTypes
                let types = this.validTypes as ValueType[];
                if (!types.some(t => t.equalsStrict(this.type))) {
                    types = [this.type, ...types];
                }

                children.push(this.typeSelectField = new UIGraphTypeSelectField({
                    id: this.id + "_type",
                    width: 100,
                    types: types,
                    selectedType: this.type,
                    showConfigureButton: this.configurableType,
                    onChange: (newType: ValueType) => {
                        if (newType === this.type) {
                            return;
                        }

                        this.changeType(newType as U[number]);
                    },
                    onConfigure: () => {
                        this.node.graph.removeInvalidEdges();
                        this.node.updateAttributeWidget(this);
                    },
                    modalContainer: this.node.graph.container,
                }));
            } else {
                children.push(this.typeLabel = new UIText({
                    text: `${this.type.name}`,
                    color: Color.UI_GRAY_LIGHT
                }));
            }

            if (!hideWidget && this.isParameterized) {
                children.push(new UITextField({
                    id: this.id + "_parameter_name",
                    value: this.parameterName || '',
                    width: this.node.graph.defaultFieldWidth,
                    onChange: (newValue: string) => {
                        this.setParameter(true, newValue);
                    }
                }));
            }
        }


        if (!hideWidget) {
            children.push(this.createFieldWidget()!);
        }

        return this.widget = new UIAttribute({
            id: this.id,
            title: this.title,
            ioType: ioTypeMap[this.ioType],
            pinColor: this.type.pinColor,
            pinShape: this.isConnected() ? UIPinShape.CircleFilled : UIPinShape.Circle,
            children,
        });
    }

    canReceiveType(type: ValueType): boolean {
        if (this.validTypes.length > 0) {
            return this.validTypes.some(validType => validType.canAccept(type));
        }

        return this.type.canAccept(type);
    }

    changeType(selectedType: U[number]) {
        this.type = selectedType.clone() as T;

        if (this.validTypes.length == 1 && !this.validTypes.some(t => t.canAccept(selectedType))) {
            this.validTypes = [this.type] as unknown as U;
        }

        this.value = new Value({type: selectedType as T, data: selectedType.getDefaultValue()});

        const fieldWidgetIndex = this.widget.children.findIndex(child => child === this.fieldWidget);
        if (fieldWidgetIndex !== -1) {
            this.widget.children.splice(fieldWidgetIndex, 1, this.createFieldWidget()!);
        }

        if (this.typeSelectField) {
            this.typeSelectField.selectedIndex = this.validTypes.findIndex(t => t.canAccept(this.type));
        } else if (this.typeLabel) {
            this.typeLabel.text = `${this.type.name}`;
        }

        this.widget.pinColor = this.type.pinColor;

        this.onTypeChange?.(selectedType);

        this.node.graph.removeInvalidEdges();
    }

    private createFieldWidget() {
        if (this.type.fieldClass) {
            // Preserve any onChange provided in type.withOptions while also
            // ensuring the attribute updates its stored value and calls the
            // attribute-level onChange (if present).
            const userOptions = this.type.withOptions ?? {};
            const { onChange: userOnChange, ...userOptsNoOnChange } = userOptions as any;

            return this.fieldWidget = new (this.type.fieldClass)({
                id: this.id + "_field",
                value: this.value.type.getter(this.value),
                width: this.node.graph.defaultFieldWidth,
                onChange: (newValue: any) => {
                    // default behavior: update backing value
                    this.value.data = newValue;

                    // call any onChange provided by the field type options
                    userOnChange?.(newValue);

                    // call attribute-level onChange hook
                    this.onChange?.(newValue);

                    this.node.attributeChanged(this);
                },
                ...userOptsNoOnChange,
            })
        } else {
            return this.fieldWidget = new UIText({text: 'No field available', color: Color.RED});
        }
    }

    isConnected() {
        return this.node.graph.isAttributeConnected(this);
    }

    getConnections() {
        return this.node.graph.getAttributeConnections(this);
    }

    onConnected() {
        this.widget.pinShape = UIPinShape.CircleFilled;
    }

    onDisconnected() {
        this.widget.pinShape = UIPinShape.Circle;
    }

    setId(newId: GraphId) {
        this.id = newId;
        this.widget.id = newId;
    }
}