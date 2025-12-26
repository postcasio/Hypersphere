import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {Compiler} from "../compiler/Compiler";
import {AssetID, MaterialLibrary, type MaterialFunction} from "../../../../../assets";
import {MaterialGraph} from "../MaterialGraph";
import {game} from "../../../../../main";
import {float} from "../types";
import {UIAssetDropTarget} from "../../../../ui/UIAssetDropTarget";

interface MaterialLibraryFunctionNodeOptions extends NodeOptions<MaterialAttribute> {
    /** Optional initial library id (mainly for variants or programmatic node creation). */
    libraryId?: AssetID;
    /** Optional initial function id. */
    functionId?: AssetID;
}

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('c7a55f52-2e7a-4dcd-bc9e-28dd1fb7aac7'),
    name: 'Library Function',
    description: 'Call a MaterialFunction from a MaterialLibrary.',
    category: 'Functions',
})
export class MaterialLibraryFunctionNode extends MaterialNode {
    intId = Math.random();

    /** Persisted selected library id. */
    @Node.serializeAssetID
    libraryId: AssetID = AssetID.Null;

    /** Persisted selected function id. */
    @Node.serializeAssetID
    functionId: AssetID = AssetID.Null;

    /** Loaded library asset (not persisted). */
    private library?: MaterialLibrary;
    /** Cached selected function (not persisted). */
    private fn?: MaterialFunction;

    libraryDropTarget!: UIAssetDropTarget;
    functionSelect!: UISelectField<string>;

    constructor(options: MaterialLibraryFunctionNodeOptions) {
        super({
            ...options,
            createChildren: false
        });

        this.createChildren(options.attributes ?? []);

        this.libraryId = options.libraryId ?? AssetID.Null;
        this.functionId = options.functionId ?? AssetID.Null;

        // Start with placeholder attributes; we'll rebuild once a library/function is chosen.
        this.addAttribute(new MaterialAttribute({
            node: this,
            title: 'Select a library + function',
            ioType: AttributeIO.Static,
            type: float(),
            value: new Value({type: float(), data: 0}),
            isModifiable: false,
            fieldOnly: true
        }));

        this.attachAttributeEvents();
    }

    getHeaderWidgets(): UIWidget[] {
        this.libraryDropTarget = new UIAssetDropTarget({
            id: `${this.id}.library`,
            assetClass: MaterialLibrary,
            value: () => {
                return this.libraryId;
            },
            onChange: async (newId: AssetID) => {
                await this.setLibraryId(newId);
            },
            width: 220,
        });

        // Note: UISelectField expects options array; we start with none.
        this.functionSelect = new UISelectField<string>({
            id: `${this.id}.function`,
            width: 220,
            options: [],
            value: () => this.functionId?.toString(),
            onChange: async (id) => {
                this.setFunctionId(new AssetID(id));
            }
        });

        return [
            this.libraryDropTarget,
            this.functionSelect,
        ];
    }

    private async setLibraryId(id: AssetID, opts?: { keepFunction?: boolean }) {
        this.libraryId = id;

        // Reset function selection unless we were asked to keep it.
        if (!opts?.keepFunction) {
            this.functionId = AssetID.Null;
        }

        if (id.isNull()) {
            this.library = undefined;
            this.fn = undefined;
            this.updateFunctionOptions([]);
            this.rebuildAttributes(undefined);
            return;
        }

        try {
            this.library = (await game.library.loadAsset(MaterialLibrary, id)).asset!;
        } catch (e) {
            console.error(`MaterialLibraryFunctionNode: failed to load library ${id}: ${String(e)}`);
            this.library = undefined;
            this.fn = undefined;
            this.updateFunctionOptions([]);
            this.rebuildAttributes(undefined);
            return;
        }

        const functions = this.library.functions ?? [];
        const options = functions.map(fn => [fn.id.toString(), fn.name]) as [string, string][];

        this.libraryDropTarget.nameText.text = this.library.name;
        this.libraryDropTarget.idText.text = this.library.id.toString();

        this.updateFunctionOptions(options);

        // If we cleared the selection, also clear attributes.
        if (this.functionId.isNull()) {
            if (functions.length > 0) {
                // Auto-select the first function for convenience.
                this.setFunctionId(functions[0]!.id);
            } else {
                this.fn = undefined;
                this.rebuildAttributes(undefined);
            }
        }
    }

    private setFunctionId(id: AssetID, rebuildAttributes: boolean = true) {
        this.functionId = id;

        if (!this.library || id.isNull()) {
            this.fn = undefined;
            this.rebuildAttributes(undefined);
            return;
        }

        const fn = this.library.getFunctionById(id);
        if (!fn) {
            this.fn = undefined;
            this.rebuildAttributes(undefined);
            return;
        }

        this.fn = fn;

        // Update node title for clarity.
        this.name = this.widget.title = fn.name;

        this.includeFunctions = [fn];

        if (rebuildAttributes) {
            this.rebuildAttributes(fn);
        }
    }

    private updateFunctionOptions(options: [string, string][]) {
        this.functionSelect.options = options;
    }

    private rebuildAttributes(fn?: MaterialFunction) {
        // Remove all current attributes.
        for (const attr of [...this.attributes]) {
            this.removeAttribute(attr);
        }

        if (!fn) {
            // Placeholder so the node isn't completely empty.
            this.addAttribute(new MaterialAttribute({
                node: this,
                title: 'Select a library + function',
                ioType: AttributeIO.Static,
                type: float(),
                value: new Value({type: float(), data: 0}),
                isModifiable: false,
                fieldOnly: true
            }));
            return;
        }

        // Inputs.
        for (const input of fn.inputs ?? []) {
            this.addAttribute(new MaterialAttribute({
                node: this,
                title: input.name,
                ioType: AttributeIO.Input,
                type: input.type,
                validTypes: [input.type],
                value: new Value({
                    type: input.type,
                    data: (input.defaultValue ? input.type.deserializeValue(input.defaultValue as any).data : input.type.getDefaultValue()) as any,
                }),
                isParameterizable: true,
                isModifiable: true,
            }));
        }

        // Outputs.
        for (const output of fn.outputs ?? []) {
            this.addAttribute(new MaterialAttribute({
                node: this,
                title: output.name,
                ioType: AttributeIO.Output,
                type: output.type,
                validTypes: [output.type],
                value: new Value({
                    type: output.type,
                    data: output.type.getDefaultValue(),
                }),
                isParameterizable: false,
                isModifiable: false,
            }));
        }

        this.graph.removeInvalidEdges();
    }

    getCode(compiler: Compiler): string[] {
        // No function selected / loaded.
        if (!this.fn || this.functionId.isNull()) return [];

        // Inputs are created first, then outputs.
        const inputs = this.attributes.filter(a => a.ioType === AttributeIO.Input);
        const outputs = this.attributes.filter(a => a.ioType === AttributeIO.Output);

        // If nobody consumes our outputs, we can skip emitting anything.
        const connectedOutputs = outputs.filter(o => o.isConnected());
        if (connectedOutputs.length === 0) return [];

        // Function return struct type is always `<functionName>_Result`.
        const structType = `${this.fn.functionName}_Result`;
        const tmp = compiler.mangleTempName(`${this.fn.functionName}_result`);

        // Evaluate arguments in-order.
        const args = inputs.map(i => compiler.getAttributeValue(i));

        const lines: string[] = [];
        lines.push(`${structType} ${tmp} = ${this.fn.functionName}(${args.join(', ')});`);

        // Wire connected outputs by renaming them to properties on the function result struct.
        // The function asset already stores the correct mangled member names.
        const fnOutputs = this.fn.outputs ?? [];

        for (let i = 0; i < outputs.length; i++) {
            const outAttr = outputs[i]!;
            if (!outAttr.isConnected()) continue;

            const fnOut = fnOutputs[i];
            // Prefer the stored mangled name; fall back to the raw name if needed.
            const member = (fnOut as any)?.mangled ?? fnOut?.name;
            if (!member) continue;

            compiler.addRename(outAttr, `${tmp}.${member}`);
        }

        return lines;
    }

    async onDeserialize() {
        await this.setLibraryId(this.libraryId, { keepFunction: true});
        this.setFunctionId(this.functionId, false);
    }
}
