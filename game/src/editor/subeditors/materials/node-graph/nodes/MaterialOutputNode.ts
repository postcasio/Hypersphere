import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {vec3} from "../types";
import {Value} from "../../../../node-graph/Value";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('53eacf62-c1ba-457f-a195-3977eb0cf500'),
    name: 'Output',
    description: 'The material output node.',
    category: 'Output'
})
export class MaterialOutputNode extends MaterialNode {
    constructor(options: NodeOptions<MaterialAttribute>) {
        super({
            ...options,
            includes: ['GBufferFragIo', 'MotionVectors']
        });

        this.addAttribute(new MaterialAttribute({
            node: this,
            title: 'Albedo',
            ioType: AttributeIO.Input,
            type: vec3(),
            value: new Value({type: vec3(), data: new Vec3(1, 1, 1)}),
            isParameterizable: true
        }));

        this.addAttribute(new MaterialAttribute({
            node: this,
            title: 'Normal',
            ioType: AttributeIO.Input,
            type: vec3(),
            value: new Value({type: vec3(), data: new Vec3(0, 0, 1)}),
            isParameterizable: true
        }));

        this.addAttribute(new MaterialAttribute({
            node: this,
            title: 'ORM',
            ioType: AttributeIO.Input,
            type: vec3(),
            value: new Value({type: vec3(), data: new Vec3(1, 0.5, 0)}),
            isParameterizable: true
        }));

        this.attachAttributeEvents();
    }

    getCode(compiler: Compiler) {
        const lines = [];

        lines.push(`OutAlbedo = vec4(${compiler.getAttributeValue(this.attributes[0]!)}, 1.0);`);
        lines.push(`OutNormal = vec4(FragTBN * ${compiler.getAttributeValue(this.attributes[1]!)}, 1.0);`);
        lines.push(`OutOrm = vec4(${compiler.getAttributeValue(this.attributes[2]!)}, 1.0);`);
        lines.push(`OutPosition = vec4(FragPos, 1.0);`);
        lines.push(`OutMotion = vec4(GetMotionVector(), 0.0, 1.0);`);
        return lines;
    }
}