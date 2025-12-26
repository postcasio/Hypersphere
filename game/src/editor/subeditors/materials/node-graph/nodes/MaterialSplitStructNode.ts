import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets";
import {MaterialGraph} from "../MaterialGraph";
import type {ValueType} from "../../../../node-graph/ValueType";
import {schemaToMaterialValueType} from "../types";
import {structOf} from "../types/MaterialStructType";
import type {MaterialStructType} from "../types/MaterialStructType";
import type {StructSchema} from "../../../../../StructDesc";

interface MaterialSplitStructNodeOptions extends NodeOptions<MaterialAttribute> {
    structType?: MaterialStructType;
}

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('d8f3e66e-8bb7-4dbe-9c1b-1ed003e3a3ea'),
    name: 'Split Struct',
    description: 'Splits a struct input into a separate output for each property.',
    category: 'Struct Operations'
})
export class MaterialSplitStructNode extends MaterialNode {
    @Node.serializeAttributeRef
    structAttr: MaterialAttribute;

    constructor(options: MaterialSplitStructNodeOptions) {
        super(options);

        const structType = options.structType ?? structOf(null);

        this.addAttribute(this.structAttr = new MaterialAttribute({
            node: this,
            title: 'Struct',
            ioType: AttributeIO.Input,
            type: structType,
            validTypes: [structOf(null)],
            value: new Value({type: structType, data: structType.getDefaultValue()}),
            isParameterizable: true
        }));

        this.updateAttributes(structType);
        this.attachAttributeEvents();
    }

    private updateAttributes(structType: ValueType) {
        // Keep the input attribute; replace all outputs.
        const outputs = this.attributes.slice(1);
        for (const out of outputs) this.removeAttribute(out);

        for (const out of this.createOutputAttributes(structType)) {
            this.addAttribute(out);
        }
    }

    private createOutputAttributes(structType: ValueType): MaterialAttribute[] {
        const attrs: MaterialAttribute[] = [];

        const materialStructType = structType as unknown as MaterialStructType;
        const structObj = (materialStructType as any).structObj as StructSchema | undefined;
        if (!structObj) return attrs;

        // Ensure it has a GLSL name (registered)
        const reg = MaterialGraph.structRegistry.getRegistrationByItem(structObj);
        if (!reg) {
            throw new Error('Struct not registered in MaterialGraph.structRegistry');
        }

        for (const key of structObj.order as (keyof any)[]) {
            const fieldName = String(key);
            const fieldSchema = (structObj.fields as any)[key];
            let fieldType;
            try {
                fieldType = schemaToMaterialValueType(fieldSchema);
            } catch (error) {
                console.log(`MaterialSplitStructNode: Unsupported field type for field '${fieldName}', skipping output attribute.`);
                // Skip unsupported field types
                continue;
            }


            attrs.push(new MaterialAttribute({
                node: this,
                title: fieldName,
                ioType: AttributeIO.Output,
                type: fieldType,
                value: new Value({type: fieldType, data: fieldType.getDefaultValue()}),
                isParameterizable: false,
                isModifiable: false
            }));
        }

        return attrs;
    }

    attachAttributeEvents() {
        this.structAttr.onTypeChange = (newType: ValueType) => {
            // Update title based on struct selection
            const st = newType as unknown as MaterialStructType;
            const structObj = (st as any).structObj as StructSchema | undefined;

            if (structObj) {
                const reg = MaterialGraph.structRegistry.getRegistrationByItem(structObj);
                const displayName = reg?.info.name ?? reg?.info.glslName ?? 'Struct';
                this.name = this.widget.title = `Split ${displayName}`;
            } else {
                this.name = this.widget.title = 'Split Struct';
            }

            this.updateAttributes(newType);
        };
    }

    getCode(compiler: Compiler) {
        const structAttr = this.structAttr;

        const st = structAttr.type as unknown as MaterialStructType;
        const structObj = (st as any).structObj as StructSchema | undefined;
        if (!structObj) return [];

        // Filter struct "order" down to ONLY fields that are supported (i.e., we actually created outputs for them).
        const supportedOrder: (keyof any)[] = [];
        for (const key of (structObj.order ?? []) as (keyof any)[]) {
            const fieldSchema = (structObj.fields as any)?.[key];
            if (!fieldSchema) continue;
            try {
                schemaToMaterialValueType(fieldSchema);
                supportedOrder.push(key);
            } catch {
                // Unsupported field types are intentionally skipped.
            }
        }

        const outputs = this.attributes.slice(1);

        outputs
            .filter(out => out.isConnected())
            .forEach(out => {
                const outIndex = outputs.indexOf(out);
                const key = supportedOrder[outIndex];
                if (key === undefined) return null;

                const fieldName = String(key);
                if (!(structObj.fields as any)?.[key]) return null;

                compiler.addRename(out, `${compiler.getAttributeValue(structAttr)}.${fieldName}`);

                return null;
                // return `${out.type.getGlslName()} ${compiler.getAttributeIdentifier(out)} = ${compiler.getAttributeValue(structAttr)}.${fieldName};`;
            });

        return [];
    }
}
