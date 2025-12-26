import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import {vec2, vec3, mat3, enumOf} from "../types";
import type {Compiler} from "../compiler/Compiler";
import type {MaterialValueType} from "../types/MaterialValueType";
import {AssetID} from "../../../../../assets";
import {MaterialGraph} from "../MaterialGraph";
import type {RegistryRegistrationOptions} from "../../../../Registry";
import type {ConstructorType} from "../../../../../types";
import {structOf} from "../types/MaterialStructType";
import {SceneBufferDesc} from "../../../../../render/SceneRenderer";

export enum FragmentInput {
    FragPos = 0,
    FragTexCoord = 1,
    FragNormal = 2,
    FragTBN = 3,
    SceneBuffer = 4
}
MaterialGraph.enumRegistry.register({
    id: new AssetID('e22e37e1-7bbf-4206-8061-254f007d6f41'),
    name: 'FragmentInput',
    labels: [
        'Position WS',
        'Texture Coordinates',
        'Normal WS',
        'TBN Matrix',
        'Scene Buffer'
    ]
})(FragmentInput);

interface MaterialInputNodeOptions extends NodeOptions<MaterialAttribute> {
    input?: FragmentInput;
}

const FRAGMENT_INPUT_DISPLAY: Record<number, string> = {
    [FragmentInput.FragPos]: 'Position WS',
    [FragmentInput.FragTexCoord]: 'Texture Coordinates',
    [FragmentInput.FragNormal]: 'Normal WS',
    [FragmentInput.FragTBN]: 'TBN Matrix',
    [FragmentInput.SceneBuffer]: 'Scene Buffer'
};

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('7f3285ea-fe65-4104-a365-8e030803d3e0'),
    description: 'Provides fragment inputs (position, texcoord, normal, or TBN).',
    category: 'Input',
    variants: [
        { name: 'Position WS', withOptions: { input: FragmentInput.FragPos } },
        { name: 'Texture Coordinates', withOptions: { input: FragmentInput.FragTexCoord } },
        { name: 'Normal WS', withOptions: { input: FragmentInput.FragNormal } },
        { name: 'TBN Matrix', withOptions: { input: FragmentInput.FragTBN } },
        { name: 'Scene Buffer', withOptions: { input: FragmentInput.SceneBuffer } }
    ]
} as RegistryRegistrationOptions<ConstructorType<MaterialInputNode>>)
export class MaterialInputNode extends MaterialNode {
    @Node.serializeAttributeRef
    inputAttr: MaterialAttribute;

    @Node.serializeAttributeRef
    outAttr: MaterialAttribute;

    constructor(options: MaterialInputNodeOptions) {
        super({
            ...options,
            includes: ['Scene']
        });

        const inputAttr = new MaterialAttribute({
            node: this,
            title: 'Source',
            ioType: AttributeIO.Static,
            type: enumOf(FragmentInput),
            value: new Value({ type: enumOf(FragmentInput), data: options.input ?? FragmentInput.FragPos }),
            isParameterizable: false,
            isModifiable: true,
            fieldOnly: true
        });

        // Add static attribute first so it appears at the top
        this.addAttribute(inputAttr);
        this.inputAttr = inputAttr;

        // Output attribute - type will be updated by updateOutputType
        const outAttr = new MaterialAttribute({
            node: this,
            title: 'Value',
            ioType: AttributeIO.Output,
            type: vec2(),
            value: new Value({ type: vec2(), data: vec2().getDefaultValue() }),
            isParameterizable: false,
            isModifiable: false
        });

        this.addAttribute(outAttr);
        this.outAttr = outAttr;

        this.updateOutputType(options.input ?? FragmentInput.FragPos);

        this.attachAttributeEvents();
    }

    getHeaderWidgets() {
        // selection moved into a static attribute; no header widgets
        return [];
    }

    updateOutputType(val: FragmentInput) {
        let newType: MaterialValueType = vec2();

        switch (val) {
            case FragmentInput.FragPos:
                newType = vec3();
                break;
            case FragmentInput.FragTexCoord:
                newType = vec2();
                break;
            case FragmentInput.FragNormal:
                newType = vec3();
                break;
            case FragmentInput.FragTBN:
                newType = mat3();
                break;
            case FragmentInput.SceneBuffer:
                newType = structOf(SceneBufferDesc);
                break;
        }

        if (!this.outAttr.type.canAccept(newType)) {
            this.outAttr.changeType(newType);
        }

        // update title to reflect selected input
        const title = FRAGMENT_INPUT_DISPLAY[val] || 'Fragment Input';
        this.name = this.widget.title = `${title}`;

        // refresh attribute UI widget if present
        this.updateAttributeWidget(this.outAttr);
    }

    getCode(compiler: Compiler) {
        const outAttr = this.outAttr;
        if (!outAttr.isConnected()) return [];

        const outId = compiler.getAttributeIdentifier(outAttr);

        console.log(`Input type is ${this.inputAttr.fieldWidget!.value}`);
        switch (this.inputAttr.fieldWidget!.value) {
            case FragmentInput.FragPos:
                return [`${outAttr.type.getGlslName()} ${outId} = FragPos;`];
            case FragmentInput.FragTexCoord:
                return [`${outAttr.type.getGlslName()} ${outId} = FragTexCoord;`];
            case FragmentInput.FragNormal:
                return [`${outAttr.type.getGlslName()} ${outId} = FragNormal;`];
            case FragmentInput.FragTBN:
                return [`${outAttr.type.getGlslName()} ${outId} = FragTBN;`];
            case FragmentInput.SceneBuffer:
                compiler.addRename(outAttr, `Scene`);
                return [];
                // return [`${outAttr.type.getGlslName()} ${outId} = GetSceneBufferData();`];
            default:
                return [];
        }
    }

    attachAttributeEvents(): void {
        this.inputAttr.onChange = (val: FragmentInput) => {
            this.updateOutputType(val);
        }
    }
}
