import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {MaterialValueType} from "../types/MaterialValueType";
import {
    bool,
    float,
    int,
    ivec2,
    ivec3,
    ivec4,
    mat3,
    mat4,
    quat,
    string,
    texture2D,
    textureCube,
    uvec2,
    uvec3,
    uvec4,
    vec2,
    vec3,
    vec4
} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";
import type {ValueType} from "../../../../node-graph/ValueType";

interface MaterialConstantNodeOptions<T extends MaterialValueType> extends NodeOptions<MaterialAttribute> {
    constantType?: T;
}

const variants = [
    {name: 'Float', withOptions: {constantType: float()}},
    {name: 'Int', withOptions: {constantType: int()}},
    {name: 'Bool', withOptions: {constantType: bool()}},
    {name: 'Vec2', withOptions: {constantType: vec2()}},
    {name: 'Vec3', withOptions: {constantType: vec3()}},
    {name: 'Vec4', withOptions: {constantType: vec4()}},
    {name: 'IVec2', withOptions: {constantType: ivec2()}},
    {name: 'IVec3', withOptions: {constantType: ivec3()}},
    {name: 'IVec4', withOptions: {constantType: ivec4()}},
    {name: 'UVec2', withOptions: {constantType: uvec2()}},
    {name: 'UVec3', withOptions: {constantType: uvec3()}},
    {name: 'UVec4', withOptions: {constantType: uvec4()}},
    {name: 'Mat3', withOptions: {constantType: mat3()}},
    {name: 'Mat4', withOptions: {constantType: mat4()}},
    {name: 'Quat', withOptions: {constantType: quat()}},
    {name: 'String', withOptions: {constantType: string()}},
    {name: 'Texture2D', withOptions: {constantType: texture2D()}},
    {name: 'TextureCube', withOptions: {constantType: textureCube()}}
];

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('ec99b059-7f80-4403-b2c3-c4a07bf04a90'),
    name: 'Constant',
    description: 'A constant value node.',
    category: 'Constants',
    variants
})
export class MaterialConstantNode<T extends MaterialValueType> extends MaterialNode {
    @Node.serializeAttributeRef
    outputAttr: MaterialAttribute;

    constructor(options: MaterialConstantNodeOptions<T>) {
        super(options);

        const constantType = (options.constantType ?? vec3());

        this.addAttribute(this.outputAttr = new MaterialAttribute({
            node: this,
            title: 'Value',
            ioType: AttributeIO.Output,
            type: constantType,
            validTypes: variants.map(variant => variant.withOptions.constantType),
            value: new Value({type: constantType, data: constantType.getDefaultValue()}),
            isParameterizable: true
        }));

        this.attachAttributeEvents();
    }

    getCode(compiler: Compiler) {
        const lines = [];

        const attribute = this.attributes[0]!;

        if (!attribute.isParameterized && (attribute.type.name !== 'texture2D' && attribute.type.name !== 'textureCube')) {
            lines.push(`${attribute.type.getGlslName()} ${compiler.getAttributeIdentifier(attribute)} = ${attribute.value.type.getGlslValue(attribute.value)};`);
        }

        return lines;
    }

    attachAttributeEvents() {
        this.outputAttr.onTypeChange = (newType: ValueType) => {
            this.name = this.widget.title = variants.find(variant => variant.withOptions.constantType === newType)?.name ?? 'Constant';
        }
    }
}