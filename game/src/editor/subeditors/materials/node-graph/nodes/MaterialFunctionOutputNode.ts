import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {
    arrayOf,
    enumOf,
    float,
    int,
    ivec2,
    ivec3, ivec4, mat3,
    mat4,
    texture2D,
    textureCube, uvec2,
    uvec3, uvec4,
    vec2,
    vec3,
    vec4
} from "../types";
import {Value} from "../../../../node-graph/Value";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets";
import {MaterialGraph} from "../MaterialGraph";
import {structOf} from "../types/MaterialStructType";

const allTypes = [
    float(), int(),
    vec2(), vec3(), vec4(),
    ivec2(), ivec3(), ivec4(),
    uvec2(), uvec3(), uvec4(),
    mat3(), mat4(),
    texture2D(), textureCube(),
    structOf(), enumOf(), arrayOf()
];

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('8b0c2d0a-95bb-4a62-9472-5f79b591c0c8'),
    name: 'Function Output',
    description: 'Output node for a MaterialFunction graph.',
    category: 'Output'
})
export class MaterialFunctionOutputNode extends MaterialNode {
    /** Static attribute (no pin) that controls output count. */
    @Node.serializeAttributeRef
    outputCountAttribute!: MaterialAttribute;

    constructor(options: NodeOptions<MaterialAttribute>) {
        super({
            ...options,
            alwaysOpen: true,
        });

        this.outputCountAttribute = new MaterialAttribute({
            node: this,
            title: 'Outputs',
            ioType: AttributeIO.Static,
            type: int(),
            value: new Value({type: int(), data: 1}),
            isModifiable: true,
            fieldOnly: false
        });

        this.addAttribute(this.outputCountAttribute);

        // Initialize outputs.
        this.setOutputCount(1);

        this.attachAttributeEvents();
    }

    private setOutputCount(desiredCount: number) {
        const current = this.getOutputAttributesInternal().length;

        if (desiredCount > current) {
            for (let i = current; i < desiredCount; i++) {
                this.addOutputAttribute(i);
            }
        } else if (desiredCount < current) {
            // Remove from the end.
            const outputs = this.getOutputAttributesInternal();
            for (let i = outputs.length - 1; i >= desiredCount; i--) {
                this.removeAttribute(outputs[i]!);
            }
        }
    }

    private addOutputAttribute(index: number) {
        // Editable display title.
        const defaultTitle = index === 0 ? 'Output' : `Output${index}`;

        // Create attribute first so the titleWidget callbacks can reference it (avoids TS self-reference).
        const attr = new MaterialAttribute({
            node: this,
            title: defaultTitle,
            ioType: AttributeIO.Input,
            validTypes: allTypes,
            type: float(),
            value: new Value({type: float(), data: 0}),
            isParameterizable: false,
        });

        attr.titleWidget = new UITextField({
            id: `${this.id}_out_${index}_title`,
            value: () => attr.title,
            width: 120,
            onChange: (value: string) => {
                attr.title = value;
                this.updateAttributeWidget(attr);
            }
        });

        this.addAttribute(attr);
    }

    getOutputAttributesInternal() {
        // Exclude static OutputCount attribute.
        return this.attributes.filter(a => a !== this.outputCountAttribute && a.ioType === AttributeIO.Input);
    }

    getCode(_compiler: Compiler): string[] {
        // The compiler function mode will interpret this node as the graph entry.
        // Emitting actual return/out wiring will be done once the output contract is finalized.

        const structType = _compiler.getFunctionStructType();

        const outputs = this.getOutputAttributesInternal().map(attr => {
            return {
                name: attr.title,
                attribute: attr,
                mangled: _compiler.mangleName(attr.title, 'o'),
                type: attr.type
            }
        });

        _compiler.setFunctionStructMembers(outputs);

        return [
            `${structType} result;`,
            ...(outputs.map(out => {
                return `result.${out.mangled} = ${_compiler.getAttributeValue(out.attribute)};`;
            })),
            `return result;`
        ];
    }

    onDeserialize() {
        // fix up all the output nodes to have a titleWidget and the correct validTypes
        for (const outAttr of this.getOutputAttributesInternal()) {
            outAttr.validTypes = allTypes;

            if (!outAttr.titleWidget) {
                outAttr.titleWidget = new UITextField({
                    id: `${this.id}_out_${outAttr.title}_title`,
                    value: () => outAttr.title,
                    width: 120,
                    onChange: (value: string) => {
                        outAttr.title = value;
                        this.updateAttributeWidget(outAttr);
                    }
                });

                this.updateAttributeWidget(outAttr);
            }
        }
    }

    attachAttributeEvents() {
        this.outputCountAttribute.onChange = (newValue) => {
            const raw = (newValue as any);
            const count = Math.max(0, Number(raw) | 0);
            this.setOutputCount(count);
        };
    }
}
