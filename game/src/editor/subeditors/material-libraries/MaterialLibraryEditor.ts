import {Subeditor} from "../Subeditor";
import {
    AssetID,
    MaterialLibrary,
    MaterialFunction,
    type MaterialFunctionOutputAttribute,
    Material
} from "../../../assets";
import {game} from "../../../main";
import type {AssetRecord} from "../../../library/Library";
import {path as pathUtils} from "../../../utils";
import {MaterialLibraryExplorerTool} from "./tools/MaterialLibraryExplorerTool";
import {MaterialLibraryFunctionTool} from "./tools/MaterialLibraryFunctionTool";
import {InspectorTool} from "../tools/InspectorTool";
import {MaterialLibraryNewFunctionModal} from "./modals/MaterialLibraryNewFunctionModal";
import {Serializer} from "./Serializer";
import {Compiler} from "../materials/node-graph/compiler/Compiler";
import type {MaterialAttribute} from "../materials/node-graph/MaterialAttribute";
import {debounced} from "../../../utils";
import {AttributeIO} from "../../node-graph/Attribute";
import {Editor} from "../../Editor";
import {materialEditorCreator, materialEditorLoader} from "../materials/MaterialEditor";

export interface MaterialLibraryEditorOptions {
    asset: MaterialLibrary;
}

@Editor.assetEditorRegistry.register({
    id: new AssetID('561a642d-ce2e-4eb5-9dfe-f08427421633'),
    name: 'Material Library Editor',
    description: 'Editor for material libraries containing reusable shader functions.',
    assetClass: MaterialLibrary,
    create: materialLibraryEditorCreator,
    load: materialLibraryEditorLoader
})
export class MaterialLibraryEditor extends Subeditor<MaterialLibrary> {
    explorerTool: MaterialLibraryExplorerTool;
    functionTool: MaterialLibraryFunctionTool;
    inspectorTool: InspectorTool<MaterialLibrary>;

    selectedFunction?: MaterialFunction;

    constructor(options: MaterialLibraryEditorOptions) {
        super({...options, title: `Material Library - ${options.asset.name}`});

        this.inspectorTool = new InspectorTool<MaterialLibrary>({
            title: 'Inspector',
            instance: 0,
            subeditor: this,
            heading: 'Material Library'
        });

        this.functionTool = new MaterialLibraryFunctionTool({
            title: 'Function',
            instance: 0,
            subeditor: this,
        });

        this.explorerTool = new MaterialLibraryExplorerTool({
            title: 'Explorer',
            instance: 0,
            subeditor: this,
            onSelectFunction: (fn) => {
                this.setSelectedFunction(fn);
            }
        });

        this.tools = [this.explorerTool, this.functionTool, this.inspectorTool];

        this.rootWindow.menuBar = new UIMenuBar({
            children: [
                new UIMenu({
                    id: new UIID('file'),
                    label: 'File',
                    children: [
                        new UIMenuItem({
                            label: 'Save',
                            onClick: async () => {
                                await this.saveAsset();
                            }
                        }),
                        new UIMenuItem({
                            label: 'Save As...',
                            onClick: async () => {
                                await this.saveAssetAs();
                            }
                        })
                    ]
                }),
                new UIMenu({
                    id: new UIID('functions'),
                    label: 'Functions',
                    children: [
                        new UIMenuItem({
                            label: 'Create...',
                            onClick: () => {
                                game.editor!.addModal(new MaterialLibraryNewFunctionModal({
                                    id: 'MaterialLibraryEditor.NewFunctionModal',
                                    container: this,
                                    onCancel: () => {
                                        // no-op
                                    },
                                    onConfirm: (functionName) => {
                                        const fn = this.createFunction(functionName);

                                        this.setSelectedFunction(fn);
                                    }
                                }));
                            }
                        })
                    ]
                })
            ]
        });
    }

    createFunction(functionName: string): MaterialFunction | undefined {
        const name = functionName.trim();
        if (!name) {
            return;
        }

        // Default compiled name is libraryName_functionName.
        const compiledName = `${this.asset.name}_${name}`.replace(/\s+/g, '_');

        const fn = new MaterialFunction({
            id: new AssetID(),
            name,
            functionName: compiledName,
            source: '',
            outputs: [],
            graph: undefined
        });

        this.asset.functions.push(fn);

        // Store in root folder by default.
        this.asset.tree.functions.push(fn.id);

        this.explorerTool.explorer.populate();

        return fn;
    }

    async initialize() {
        // Start with library itself selected.
        this.inspectorTool.setTarget(this.asset, `Library: ${this.asset.name}`);
    }

    setSelectedFunction(fn?: MaterialFunction) {
        this.selectedFunction = fn;
        this.functionTool.setFunction(fn);

        if (fn) {
            this.inspectorTool.setTarget(fn, `Function: ${fn.name}`);
        } else {
            this.inspectorTool.setTarget(this.asset, `Library: ${this.asset.name}`);
        }
    }

    /**
     * Compile the selected function's node graph into GLSL source and store it on the function.
     *
     * Contract:
     * - Input: selectedFunction + functionTool.outputNode must exist.
     * - Output: selectedFunction.source updated (and outputs list updated when possible).
     */
    async compileSelectedFunction() {
        const fn = this.selectedFunction;
        const outputNode = this.functionTool.outputNode;

        if (!fn || !outputNode) {
            return;
        }

        try {
            const compiler = new Compiler();
            fn.source = await compiler.compileFunctionSource(outputNode, {
                functionName: fn.functionName,
            });
            fn.includes = compiler.getIncludesList();
            fn.includeFunctions = compiler.getIncludedFunctionIDs();
            console.log(`Includes: ${JSON.stringify(fn.includes)}`);

            // Best-effort: persist declared outputs from the output node attribute titles.
            // (This keeps the library data consistent even if we haven't formalized types yet.)
            const outputs: MaterialFunctionOutputAttribute[] = compiler.functionStructMembers.map(a => ({
                    name: a.name,
                    mangled: a.mangled,
                    type: a.type,
                }));

            // Only assign if the structure matches expected shape (avoid breaking if outputs change).
            if (Array.isArray(outputs)) {
                (fn as any).outputs = outputs;
            }

            fn.inputs = Array.from(compiler.parameters.entries()).map(([attr, param]) => {
                return {
                    mangled: param.mangled,
                    name: param.name,
                    type: param.type,
                    defaultValue: param.defaultValue
                };
            });

        } catch (e) {
            console.error(`Failed to compile function '${fn.name}': ${String(e)}`);
        }
    }

    @debounced(30)
    handleAttributeChange(_attribute: MaterialAttribute) {
        // Match MaterialEditor: parameter-only changes could be uniform updates in shader mode,
        // but functions compile to source, so any change recompiles.
        this.compileSelectedFunction();
    }

    @debounced(30)
    handleGraphChange() {
        this.compileSelectedFunction();
    }

    private async saveAsset() {
        if (this.asset && !this.asset.id.isNull()) {
            await this.compileSelectedFunction();

            const serializer = new Serializer();
            const data = serializer.serializeLibrary(this);
            const dataStr = JSON.stringify(data, null, 2);
            await fs.writeText(game.library.getAssetPath(this.asset.id), dataStr);
        } else {
            return this.saveAssetAs();
        }
    }

    private async saveAssetAs() {
        await this.compileSelectedFunction();

        let initialPath;

        if (this.asset && !this.asset.id.isNull()) {
            initialPath = game.library.resolveAssetPath(game.library.getAssetRecordById(this.asset.id)!);
        } else {
            initialPath = game.library.rootPath;
        }

        const path = app.window.saveFileDialog(initialPath, [{
            name: 'Material Libraries',
            extensions: 'hmlib'
        }]);

        if (path === null) {
            return;
        }

        const libraryPath = fs.pathRelativeTo(path, game.library.rootPath);

        const copy = this.asset.clone();
        copy.id = new AssetID();
        copy.name = pathUtils.basename(path, '.hmlib');

        if (fs.fileExists(path)) {
            const existingRecord = game.library.getAssetRecordByPath(libraryPath);
            if (existingRecord) {
                copy.id = existingRecord.id;
            }
        }

        const serializer = new Serializer();
        const dataStr = JSON.stringify(serializer.serializeLibrary(this), null, 2);
        await fs.writeText(path, dataStr);

        const record: AssetRecord = {
            id: copy.id,
            path: libraryPath,
            type: MaterialLibrary,
            name: copy.name,
            depends: []
        };

        game.library.persistAsset(record);

        this.asset = copy;
        this.updateWindowState(`Material Library - ${this.asset.name}`);

        // Rebind inspector to new asset instance.
        if (!this.selectedFunction) {
            this.inspectorTool.setTarget(this.asset, `Library: ${this.asset.name}`);
        }
    }
}

export async function materialLibraryEditorLoader(id: AssetID): Promise<MaterialLibraryEditor> {
    const editor = new MaterialLibraryEditor({
        asset: (await game.library.loadAsset(MaterialLibrary, id)).asset!
    });

    await editor.initialize();

    try {
        const raw = JSON.parse(await fs.readText(game.library.getAssetPath(id)));
        const serializer = new Serializer();
        await serializer.deserializeLibrary(editor, raw);

        // Keep function sources in sync on load (mirrors MaterialEditor compile-on-load).
        await editor.compileSelectedFunction();
    } catch (e) {
        console.error(`Failed to deserialize material library: ${String(e)}`);
    }

    return editor;
}

export async function materialLibraryEditorCreator(): Promise<MaterialLibraryEditor> {
    const emptyLibrary = new MaterialLibrary({
        name: 'NewMaterialLibrary',
        id: AssetID.Null,
        functions: []
    });

    const editor = new MaterialLibraryEditor({
        asset: emptyLibrary
    });

    await editor.initialize();

    return editor;
}
