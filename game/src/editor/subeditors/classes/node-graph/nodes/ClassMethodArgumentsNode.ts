import {
    HypergraphAttribute,
    HypergraphGraph,
    HypergraphNode,
    type HypergraphNodeOptions
} from "../../../../../hypergraph";
import {Node} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import {AssetID} from "../../../../../assets";
import {anyType, boolean, classType, execute, number, string, voidType} from "../../../../../hypergraph/types";

const defaultValidTypes = [
    execute(), number(), boolean(), string(),
    voidType(), classType(), anyType()
];

@HypergraphGraph.nodeRegistry.register({
    id: new AssetID('fb2c8c63-3183-4f6d-af34-909b17f7f628'),
    name: 'Method Arguments',
    description: 'Defines the input arguments that a class method receives.',
    category: 'Input'
})
export class ClassMethodArgumentsNode extends HypergraphNode {
    /** Static attribute (no pin) that controls argument count. */
    @Node.serializeAttributeRef
    argumentCountAttribute!: HypergraphAttribute;

    constructor(options: HypergraphNodeOptions) {
        super({
            ...options,
            alwaysOpen: true,
        });

        this.argumentCountAttribute = new HypergraphAttribute({
            node: this,
            title: 'Arguments',
            ioType: AttributeIO.Static,
            type: number(),
            value: new Value({type: number(), data: 0}),
            isModifiable: true,
            fieldOnly: false,
        });

        this.addAttribute(this.argumentCountAttribute);

        // Initialize pins.
        this.setArgumentCount(0);

        this.attachAttributeEvents();
    }

    attachAttributeEvents() {
        this.argumentCountAttribute.onChange = (newValue) => {
            const raw = (newValue as any);
            const count = Math.max(0, Number(raw) | 0);
            this.setArgumentCount(count);
        };
    }

    private setArgumentCount(desiredCount: number) {
        const current = this.getArgumentAttributesInternal().length;

        if (desiredCount > current) {
            for (let i = current; i < desiredCount; i++) {
                this.addArgumentAttribute(i);
            }
        } else if (desiredCount < current) {
            const args = this.getArgumentAttributesInternal();
            for (let i = args.length - 1; i >= desiredCount; i--) {
                this.removeAttribute(args[i]!);
            }
        }
    }

    private addArgumentAttribute(index: number) {
        const defaultTitle = index === 0 ? 'Arg' : `Arg${index}`;

        const attr = new HypergraphAttribute({
            node: this,
            title: defaultTitle,
            ioType: AttributeIO.Output,
            validTypes: defaultValidTypes,
            type: number(),
            value: new Value({type: number(), data: 0}),
            isParameterizable: false,
        });

        // Editable display title.
        attr.titleWidget = new UITextField({
            id: `${this.id}_arg_${index}_title`,
            value: () => attr.title,
            width: 120,
            onChange: (value: string) => {
                attr.title = value;
                this.updateAttributeWidget(attr);
            }
        });

        this.addAttribute(attr);
    }

    private getArgumentAttributesInternal() {
        return this.attributes.filter(a => a !== this.argumentCountAttribute && a.ioType === AttributeIO.Output);
    }

    onDeserialize() {
        // Fix up pins to have titleWidget + validTypes after graph deserialization.
        for (const argAttr of this.getArgumentAttributesInternal()) {
            argAttr.validTypes = defaultValidTypes;

            if (!argAttr.titleWidget) {
                argAttr.titleWidget = new UITextField({
                    id: `${this.id}_arg_${argAttr.title}_title`,
                    value: () => argAttr.title,
                    width: 120,
                    onChange: (value: string) => {
                        argAttr.title = value;
                        this.updateAttributeWidget(argAttr);
                    }
                });

                this.updateAttributeWidget(argAttr);
            }
        }

        // Ensure count matches pin state.
        if (this.argumentCountAttribute) {
            const current = this.getArgumentAttributesInternal().length;
            (this.argumentCountAttribute.value as any).data = current;
            this.updateAttributeWidget(this.argumentCountAttribute);
        }

        this.attachAttributeEvents();
    }
}

