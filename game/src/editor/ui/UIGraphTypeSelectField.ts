import type {ValueType} from "../node-graph/ValueType";
import {
    GraphTypeConfigurationModal,
    type GraphTypeConfigurationModalInfo
} from "../node-graph/GraphTypeConfigurationModal";
import type {ModalContainer} from "../Modal";

export interface UIGraphTypeSelectFieldOptions {
    id: string;
    /** All available types to choose from. */
    types: ValueType[];
    /** The currently selected type. */
    selectedType: ValueType | undefined;
    /** Width for the select field. */
    width?: number;
    /** Called when the selected type changes. */
    onChange?: (newType: ValueType) => void;
    /** Called after type configuration modal is confirmed (type may have been mutated). */
    onConfigure?: () => void;
    /** Container that can display modals (must have an `addModal` method). */
    modalContainer?: ModalContainer;
    /** Whether to show the configure button. Defaults to true. */
    showConfigureButton?: boolean;
    /** Optional: include an "(none)" option at the start. */
    includeNoneOption?: boolean;
    /** Optional: whether the type can be changed. if false, the type can only be configured. Defaults to true. */
    canChangeType?: boolean;
}

/**
 * A composite UI widget consisting of a UISelectField for choosing a graph type
 * and a configure button (UIIcon.MoreHoriz) that opens a type configuration modal.
 *
 * Extends UIHorizontalContainer so it can be used anywhere a container is expected.
 */
export class UIGraphTypeSelectField extends UIHorizontalContainer<UIWidget> {
    selectField?: UISelectField<ValueType | undefined>;
    configureButton?: UIButton;

    private _selectedType: ValueType | undefined;
    private readonly types: ValueType[];
    private readonly onChange?: (newType: ValueType) => void;
    private readonly onConfigure?: () => void;
    private readonly modalContainer?: ModalContainer;
    private readonly canChangeType: boolean;

    constructor(options: UIGraphTypeSelectFieldOptions) {
        super({
            id: options.id
        });

        this.types = options.types;
        this._selectedType = options.selectedType;
        this.onChange = options.onChange;
        this.onConfigure = options.onConfigure;
        this.modalContainer = options.modalContainer;
        this.canChangeType = options.canChangeType ?? true;

        const showConfigureButton = options.showConfigureButton ?? true;
        const includeNoneOption = options.includeNoneOption ?? false;

        // Determine whether the incoming selected type should be injected into the options.
        // Rules:
        // - if selected type isn't found in `types` => inject
        // - OR if it matches a found type that isAny, but selected type is NOT isAny => inject
        const incomingSelected = this._selectedType;
        const foundTypeIndex = incomingSelected
            ? this.types.findIndex(t => t.equalsStrict(incomingSelected))
            : -1;
        const foundType = foundTypeIndex >= 0 ? this.types[foundTypeIndex] : undefined;
        const shouldInjectSelected = !!incomingSelected && (
            foundTypeIndex < 0
        );

        // Build options array
        const typeOptions: [ValueType, string][] = [
            ...(shouldInjectSelected ? [[incomingSelected!, incomingSelected!.name] as [ValueType, string]] : []),
            ...this.types.map((t, idx) => (idx === foundTypeIndex ? [incomingSelected!, incomingSelected!.name] : [t, t.name]) as [ValueType, string])
        ];
        const selectOptions: [ValueType | undefined, string][] = includeNoneOption
            ? [[undefined, '(none)'], ...typeOptions]
            : typeOptions;

        // Find selected index
        let selectedIndex: number;
        if (incomingSelected) {
            if (shouldInjectSelected) {
                // injected option is always the first type option
                selectedIndex = includeNoneOption ? 1 : 0;
            } else {
                selectedIndex = includeNoneOption ? foundTypeIndex + 1 : foundTypeIndex;
                if (selectedIndex < 0) selectedIndex = 0;
            }
        } else {
            selectedIndex = 0;
        }

        if (this.canChangeType) {
            // Create select field
            this.selectField = new UISelectField<ValueType | undefined>({
                id: `${options.id}.select`,
                options: selectOptions,
                selectedIndex: selectedIndex >= 0 ? selectedIndex : 0,
                width: options.width,
                onChange: (newType: ValueType | undefined) => {
                    this._selectedType = newType?.clone() as ValueType | undefined;
                    if (newType) {
                        this.onChange?.(newType);
                    }
                }
            });

            this.children.push(this.selectField);
        }

        // Create configure button
        if (showConfigureButton && this.modalContainer) {
            this.children.push(new UISameLine());

            this.configureButton = new UIButton({
                id: `${options.id}.configure`,
                label: UIIcon.MoreHoriz,
                onClick: async () => {
                    if (!this._selectedType) return;

                    const modal = new GraphTypeConfigurationModal({
                        container: this.modalContainer!,
                        id: this.id + `.TypeConfigModal`,
                        onConfirm: () => {
                            this.onConfigure?.();
                            this.onChange?.(this._selectedType!);
                        },
                        onCancel: () => {
                        }
                    });

                    const info = this._selectedType.getConfigurationModal?.(this.id + `.TypeConfigModal`, modal);
                    modal.setInfo(info ?? {contents: new UIText({text: "No configurable options for this type."})});

                    this.modalContainer!.addModal(modal);
                    console.log('Added modal', modal, 'to container', this.modalContainer);
                }
            });

            this.children.push(this.configureButton);
        }
    }

    get selectedType(): ValueType | undefined {
        return this._selectedType;
    }

    set selectedType(type: ValueType | undefined) {
        this._selectedType = type;

        if (!this.selectField) {
            return;
        }

        // Mirror constructor behavior: if `type` can't be represented by the base types list,
        // (or it would collapse to an isAny entry), inject it (without the (none) entry handling).
        if (type) {
            const idx = this.types.findIndex(t => t.equalsStrict(type));
            const found = idx >= 0 ? this.types[idx] : undefined;
            const shouldInject = idx < 0 || ((found as any)?.isAny === true && (type as any)?.isAny !== true);

            // If the select field doesn't already have this type at the top, rebuild the options.
            const currentFirstType = this.selectField.options?.[0]?.[0] as any;
            const hasInjected = currentFirstType && (currentFirstType as ValueType).equalsStrict?.(type);
            if (shouldInject && !hasInjected) {
                this.selectField.options = [
                    [type, type.name],
                    ...this.types.map(t => [t, t.name] as [ValueType, string])
                ];
                this.selectField.selectedIndex = 0;
                return;
            }

            if (!shouldInject) {
                // Ensure options are reset if previously injected.
                if (this.selectField.options?.length !== this.types.length) {
                    this.selectField.options = this.types.map(t => [t, t.name] as [ValueType, string]);
                }

                if (idx >= 0) {
                    this.selectField.selectedIndex = idx;
                    return;
                }
            }
        }

        this.selectField.selectedIndex = 0;
    }

    /** Direct access to the underlying select field's selectedIndex. */
    get selectedIndex(): number {
        return this.selectField?.selectedIndex ?? -1;
    }

    set selectedIndex(index: number) {
        if (!this.selectField) {
            return;
        }
        this.selectField.selectedIndex = index;
    }
}

