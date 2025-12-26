import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {ValueType} from "../../../../node-graph/ValueType";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets";
import {MaterialGraph} from "../MaterialGraph";
import {arrayOf, float, int} from "../types";
import type {MaterialArrayType} from "../types/MaterialArrayType";

interface MaterialGetArrayElementNodeOptions extends NodeOptions<MaterialAttribute> {
}

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('10eefd4e-c8bd-47fb-b798-2327ca47a2ff'),
    name: 'Get Array Element',
    description: 'Index into an array and output the element at the given index.',
    category: 'Array Operations'
})
export class MaterialGetArrayElementNode extends MaterialNode {
    @Node.serializeAttributeRef
    arrayAttr: MaterialAttribute;

    @Node.serializeAttributeRef
    indexAttr: MaterialAttribute;

    @Node.serializeAttributeRef
    elementAttr: MaterialAttribute;

    constructor(options: MaterialGetArrayElementNodeOptions) {
        super(options);

        const defaultArrayType = arrayOf();

        this.addAttribute(this.arrayAttr = new MaterialAttribute({
            node: this,
            title: 'Array',
            ioType: AttributeIO.Input,
            type: defaultArrayType,
            validTypes: [arrayOf()],
            value: new Value({type: defaultArrayType, data: defaultArrayType.getDefaultValue()}),
            isParameterizable: true,
            isModifiable: true,
        }));

        const indexType = int();
        this.addAttribute(this.indexAttr = new MaterialAttribute({
            node: this,
            title: 'Index',
            ioType: AttributeIO.Input,
            type: indexType,
            validTypes: [indexType],
            value: new Value({type: indexType, data: 0}),
            isParameterizable: true,
            isModifiable: true,
        }));

        // Output element type is derived from the array type; default to float for a stable GLSL type.
        const initialElementType = float();
        this.addAttribute(this.elementAttr = new MaterialAttribute({
            node: this,
            title: 'Element',
            ioType: AttributeIO.Output,
            type: initialElementType,
            value: new Value({type: initialElementType, data: initialElementType.getDefaultValue()}),
            isParameterizable: false,
            isModifiable: false,
        }));

        this.attachArrayAttributeEvents();
    }

    getCode(compiler: Compiler) {
        const arrayValue = compiler.getAttributeValue(this.arrayAttr);
        const indexValue = compiler.getAttributeValue(this.indexAttr);

        const outType = this.elementAttr.type;
        const outId = compiler.getAttributeIdentifier(this.elementAttr);

        return [`${outType.getGlslName()} ${outId} = ${arrayValue}[${indexValue}];`];
    }

    private attachArrayAttributeEvents() {
        this.arrayAttr.onTypeChange = (newType: ValueType) => {
            const arrayType = newType as MaterialArrayType<any>;
            const elementType = arrayType.elementType;
            if (!elementType) return;

            // Attribute API uses changeType() to update widgets/edges safely.
            this.elementAttr.changeType(elementType as any);
        };
    }
}
