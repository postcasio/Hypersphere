import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {MaterialValueType} from "../types/MaterialValueType";
import {float, int, ivec2, ivec3, ivec4, quat, uvec2, uvec3, uvec4, vec2, vec3, vec4} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";
import type {ValueType} from "../../../../node-graph/ValueType";

interface ComponentDef {
    components: string[];
    type: MaterialValueType;
}

const componentDefs: Map<string, ComponentDef> = new Map([
    ['vec2', {components: ['X', 'Y'], type: float()}],
    ['vec3', {components: ['X', 'Y', 'Z'], type: float()}],
    ['vec4', {components: ['X', 'Y', 'Z', 'W'], type: float()}],
    ['ivec2', {components: ['X', 'Y'], type: int()}],
    ['ivec3', {components: ['X', 'Y', 'Z'], type: int()}],
    ['ivec4', {components: ['X', 'Y', 'Z', 'W'], type: int()}],
    ['uvec2', {components: ['X', 'Y'], type: int()}],
    ['uvec3', {components: ['X', 'Y', 'Z'], type: int()}],
    ['uvec4', {components: ['X', 'Y', 'Z', 'W'], type: int()}],
    ['quat', {components: ['X', 'Y', 'Z', 'W'], type: float()}]
]);

interface MaterialSplitVectorNodeOptions<T extends MaterialValueType> extends NodeOptions<MaterialAttribute<T>> {
    vectorType?: T;
}

const variants = [
    {name: 'Split Vec2', withOptions: {vectorType: vec2()}},
    {name: 'Split Vec3', withOptions: {vectorType: vec3()}},
    {name: 'Split Vec4', withOptions: {vectorType: vec4()}},
    {name: 'Split IVec2', withOptions: {vectorType: ivec2()}},
    {name: 'Split IVec3', withOptions: {vectorType: ivec3()}},
    {name: 'Split IVec4', withOptions: {vectorType: ivec4()}},
    {name: 'Split UVec2', withOptions: {vectorType: uvec2()}},
    {name: 'Split UVec3', withOptions: {vectorType: uvec3()}},
    {name: 'Split UVec4', withOptions: {vectorType: uvec4()}},
    {name: 'Split Quat', withOptions: {vectorType: quat()}}
];

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('c6d4049b-a123-4a8f-887b-e8008bc77085'),
    name: 'Split Vector',
    description: 'Split a vector or quat into its individual components.',
    category: 'Vector Operations',
    variants
})
export class MaterialSplitVectorNode<T extends MaterialValueType> extends MaterialNode {
    @Node.serializeAttributeRef
    vectorAttr: MaterialAttribute;

    constructor(options: MaterialSplitVectorNodeOptions<T>) {
        super(options);

        const vectorType = options.vectorType ?? vec3();

        this.addAttribute(this.vectorAttr = new MaterialAttribute({
            node: this,
            title: 'Vector',
            ioType: AttributeIO.Input,
            type: vectorType,
            validTypes: variants.map(variant => variant.withOptions.vectorType),
            value: new Value({type: vectorType, data: vectorType.getDefaultValue()}),
            isParameterizable: true
        }));

        this.updateAttributes(vectorType);

        this.attachAttributeEvents();
    }

    updateAttributes(vectorType: ValueType) {
        const oldAttributes = this.attributes.slice(1);
        for (const oldAttr of oldAttributes) {
            this.removeAttribute(oldAttr);
        }
        for (const attr of this.createOutputAttributes(vectorType)) {
            this.addAttribute(attr);
        }
    }

    getCode(compiler: Compiler) {
        const vectorAttr = this.attributes[0]!;

        // return this.attributes
        //     .slice(1)
        //     .filter(attr => attr.isConnected())
        //     .map(attr => {
        //         return `${attr.type.getGlslName()} ${compiler.getAttributeIdentifier(attr)} = ${compiler.getAttributeValue(vectorAttr)}.${attr.title.toLowerCase()};`;
        //     });

        for (const attr of this.attributes.slice(1)) {
            if (attr.isConnected()) {
                compiler.addRename(attr, `${compiler.getAttributeValue(vectorAttr)}.${attr.title.toLowerCase()}`);
            }
        }

        return [];
    }

    private createOutputAttributes(vectorType: ValueType): MaterialAttribute[] {
        const attrs: MaterialAttribute[] = [];

        const compDef = componentDefs.get(vectorType.name);
        if (!compDef) {
            throw new Error(`Unsupported vector type for MaterialSplitVectorNode: ${vectorType.name}`);
        }

        for (const component of compDef.components) {
            attrs.push(new MaterialAttribute({
                node: this,
                title: component,
                ioType: AttributeIO.Output,
                type: compDef.type,
                value: new Value({type: compDef.type, data: compDef.type.getDefaultValue()}),
                isParameterizable: false,
                isModifiable: false
            }));
        }

        return attrs;
    }

    attachAttributeEvents() {
        this.vectorAttr.onTypeChange = (newType: ValueType) => {
            this.name = this.widget.title = `${variants.find(variant => variant.withOptions.vectorType === newType)?.name ?? 'Split Vector'}`;
            this.updateAttributes(newType);
        }
    }
}