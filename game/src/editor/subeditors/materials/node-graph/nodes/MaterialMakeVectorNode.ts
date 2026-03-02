import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {MaterialValueType} from "../types/MaterialValueType";
import {float, int, ivec2, ivec3, ivec4, quat, uvec2, uvec3, uvec4, vec2, vec3, vec4} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets";
import {MaterialGraph} from "../MaterialGraph";
import type {ValueType} from "../../../../node-graph/ValueType";
import type {RegistryVariant} from "../../../../../Registry";
import type {ConstructorType} from "../../../../../types";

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

interface MaterialMakeVectorNodeOptions<T extends MaterialValueType> extends NodeOptions<MaterialAttribute<T>> {
    vectorType?: T;
}

const variants: RegistryVariant<ConstructorType<MaterialMakeVectorNode, ConstructorParameters<typeof MaterialMakeVectorNode>>>[] = [
    {name: 'Make Vec2', withOptions: {vectorType: vec2()}},
    {name: 'Make Vec3', withOptions: {vectorType: vec3()}},
    {name: 'Make Vec4', withOptions: {vectorType: vec4()}},
    {name: 'Make IVec2', withOptions: {vectorType: ivec2()}},
    {name: 'Make IVec3', withOptions: {vectorType: ivec3()}},
    {name: 'Make IVec4', withOptions: {vectorType: ivec4()}},
    {name: 'Make UVec2', withOptions: {vectorType: uvec2()}},
    {name: 'Make UVec3', withOptions: {vectorType: uvec3()}},
    {name: 'Make UVec4', withOptions: {vectorType: uvec4()}},
    {name: 'Make Quat', withOptions: {vectorType: quat()}}
];

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('1d7ba94b-bd20-4e32-bc83-36842a47fc15'),
    name: 'Make Vector',
    description: 'Make a vector or quat from its individual components.',
    category: 'Vector Operations',
    variants
})
export class MaterialMakeVectorNode<T extends MaterialValueType = MaterialValueType> extends MaterialNode {
    @Node.serializeAttributeRef
    vectorAttr: MaterialAttribute;

    constructor(options: MaterialMakeVectorNodeOptions<T>) {
        super(options);

        const vectorType = options.vectorType ?? vec3();

        this.addAttribute(this.vectorAttr = new MaterialAttribute({
            node: this,
            title: 'Vector',
            ioType: AttributeIO.Output,
            type: vectorType,
            validTypes: variants.map(variant => variant.withOptions!.vectorType!),
            value: new Value({type: vectorType, data: vectorType.getDefaultValue()}),
            isParameterizable: false,
            isModifiable: false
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
        const lines: string[] = [];

        const vectorAttr = this.attributes[0]!;

        const components = this.attributes.slice(1).map(attr => {
            return compiler.getAttributeValue(attr)
        }).join(', ');

        lines.push(`${vectorAttr.type.getGlslName()} ${compiler.getAttributeIdentifier(vectorAttr)} = ${vectorAttr.type.getGlslName()}(${components});`);

        return lines;
    }

    private createOutputAttributes(vectorType: ValueType): MaterialAttribute[] {
        const attrs: MaterialAttribute[] = [];

        const compDef = componentDefs.get(vectorType.name);
        if (!compDef) {
            throw new Error(`Unsupported vector type for MaterialMakeVectorNode: ${vectorType.name}`);
        }

        for (const component of compDef.components) {
            attrs.push(new MaterialAttribute({
                node: this,
                title: component,
                ioType: AttributeIO.Input,
                type: compDef.type,
                value: new Value({type: compDef.type, data: compDef.type.getDefaultValue()}),
                isParameterizable: true,
                isModifiable: true
            }));
        }

        return attrs;
    }

    attachAttributeEvents() {
        this.vectorAttr.onTypeChange = (newType: ValueType) => {
            this.name = this.widget.title = `${variants.find(variant => variant.withOptions!.vectorType === newType)?.name ?? 'Make Vector'}`;
            this.updateAttributes(newType);
        }
    }
}