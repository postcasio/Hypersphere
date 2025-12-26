import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import {vec3} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('5dd0691e-d814-422b-b5c6-084dc748d85f'),
    name: 'Unpack Normal',
    description: 'Unpack a packed normal from a texture.',
    category: 'Math'
})
export class MaterialUnpackNormalNode extends MaterialNode {
    @Node.serializeAttributeRef
    inputAttr: MaterialAttribute;
    @Node.serializeAttributeRef
    outputAttr: MaterialAttribute;

    constructor(options: NodeOptions<MaterialAttribute>) {
        super({
            ...options,
            includes: ['UnpackNormal']
        });

        const input = new MaterialAttribute({
            node: this,
            title: 'Input',
            ioType: AttributeIO.Input,
            type: vec3(),
            value: new Value({type: vec3(), data: vec3().getDefaultValue()}),
            isParameterizable: true,
            isModifiable: true
        });

        const output = new MaterialAttribute({
            node: this,
            title: 'Normal',
            ioType: AttributeIO.Output,
            type: vec3(),
            value: new Value({type: vec3(), data: vec3().getDefaultValue()}),
            isParameterizable: false,
            isModifiable: false
        });

        this.addAttribute(input);
        this.addAttribute(output);

        this.inputAttr = input;
        this.outputAttr = output;
    }

    getCode(compiler: Compiler) {
        const inAttr = this.inputAttr;
        const outAttr = this.outputAttr;

        if (!outAttr.isConnected()) return [];

        const inVal = compiler.getAttributeValue(inAttr);
        const outId = compiler.getAttributeIdentifier(outAttr);

        return [`${outAttr.type.getGlslName()} ${outId} = UnpackNormal(${inVal});`];
    }
}
