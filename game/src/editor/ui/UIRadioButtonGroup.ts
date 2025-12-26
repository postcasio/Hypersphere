import {resolveValue} from "../../utils";

export interface UIToggleButtonGroupOptions {
    selectedIndex?: number | (() => number);
    onChange?: (selectedIndex: number) => void;
    children?: UIButton[];
}

export class UIRadioButtonGroup extends UIHorizontalContainer<UIButton> {
    selectedIndex: number | (() => number);
    onChange?: (selected: number) => void;

    constructor(options: UIToggleButtonGroupOptions) {
        super({ children: options.children || [] });

        this.selectedIndex = options.selectedIndex || 0;
        this.onChange = options.onChange;

        const selected = resolveValue(this.selectedIndex);

        for (let i = 0; i < this.children.length; i++) {
            const button = this.children[i]!;
            button.active = (i === selected);
            button.onClick = () => {
                const prev = this.children[resolveValue(this.selectedIndex)];
                if (prev === button) {
                    return; // already selected
                }
                if (prev) {
                    prev.active = false;
                }
                this.selectedIndex = i;
                button.active = true;

                this.onChange?.(i);

            }
        }
    }
}