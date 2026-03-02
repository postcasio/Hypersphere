import {Subeditor} from "../Subeditor";
import {Class, AssetID, type ClassMethod, type ClassProperty} from "../../../assets";
import {ClassExplorerTool, type InheritedMember} from "./tools/ClassExplorerTool";
import {Editor} from "../../Editor";
import {game} from "../../../main";
import {ClassPickParentModal} from "./modals/ClassPickParentModal";
import {ClassNodeGraphTool} from "./tools/ClassNodeGraphTool";
import {Serializer} from "./Serializer";
import {Serializer as NodeGraphSerializer} from "../../node-graph/Serializer";
import type {AssetRecord} from "../../../library/Library";
import {path as pathUtils} from "../../../utils";
import type {ClassMethodData, ClassPropertyData} from "../../../assets/loaders/Class";
import {voidType} from "../../../hypergraph/types";
import {HypergraphAttribute, HypergraphGraph} from "../../../hypergraph";
import {Hypergraph} from "../../../hypergraph/Hypergraph";
import './node-graph/nodes/init';
import {ClassMethodArgumentsNode} from "./node-graph/nodes/ClassMethodArgumentsNode";
import {EditorModal, type ModalContainer} from "../../Modal";

export interface ClassEditorOptions {
    asset: Class;
}

@Editor.assetEditorRegistry.register({
    id: new AssetID('2a4f2c2f-5cfe-4ec2-b3c7-032d40b685fe'),
    name: 'Class Editor',
    description: 'Editor for class assets.',
    assetClass: Class,
    create: classEditorCreator,
    load: classEditorLoader
})
export class ClassEditor extends Subeditor<Class> implements ModalContainer {
    explorerTool: ClassExplorerTool;
    nodeGraphTool: ClassNodeGraphTool;

    /** Editor-side state for all methods (data as stored in JSON). */
    methodData: ClassMethodData[] = [];

    /** Editor-side state for all properties (data as stored in JSON). */
    propertyData: ClassPropertyData[] = [];

    /** Currently selected method name (used to decide which graph to show/save). */
    selectedMethodName?: string;

    serializer: Serializer = new Serializer();

    constructor(options: ClassEditorOptions) {
        super({...options, title: `Class - ${options.asset.name}`});

        this.explorerTool = new ClassExplorerTool({
            title: 'Inspector',
            instance: 0,
            subeditor: this,
            heading: 'Class Properties'
        });

        // Build initial UI.
        this.explorerTool.update();

        this.nodeGraphTool = new ClassNodeGraphTool({
            title: 'Node Graph',
            instance: 0,
            subeditor: this,
        });

        // Inspector callbacks: add empty method/property to the asset and initialize editor-side data.
        this.explorerTool.onMethodAddClick = () => {
            // Create a unique-ish name.
            const baseName = 'NewMethod';
            const existing = new Set(this.asset.methods.map(m => m.name));
            let name = baseName;
            let i = 1;
            while (existing.has(name)) {
                name = `${baseName}${i++}`;
            }

            // Asset-level method entry.
            this.asset.methods.push({
                name,
                returnType: voidType(),
                arguments: []
            });

            this.nodeGraphTool.graph.clear();

            // Editor-side serialized method data (graph will be filled on save).
            const methodData = this.serializer.serializeMethod(
                this,
                this.asset.methods.at(-1)!,
                this.serializer.serializeLiveGraph(this)
            );

            this.methodData.push(methodData);
            this.selectedMethodName = methodData.name;

            this.explorerTool.update();
        };

        this.explorerTool.onPropertyAddClick = () => {
            const baseName = 'newProperty';
            const existing = new Set(this.asset.properties.map(p => p.name));
            let name = baseName;
            let i = 1;
            while (existing.has(name)) {
                name = `${baseName}${i++}`;
            }

            const defaultType = voidType();

            this.asset.properties.push({
                name,
                type: defaultType,
                initialValue: undefined
            });

            const propertyData = this.serializer.serializeProperty(this, this.asset.properties.at(-1)!);

            this.propertyData.push(propertyData);

            this.explorerTool.update();
        };

        this.explorerTool.onOverrideMethod = (inherited) => {
            this.overrideInheritedMethod(inherited);
        };

        this.explorerTool.onOverrideProperty = (inherited) => {
            this.overrideInheritedProperty(inherited);
        };

        this.tools = [this.explorerTool, this.nodeGraphTool];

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
                })
            ]
        });
    }

    async initialize() {
        // no-op for now (kept for parity with other editors)
    }

    private async saveAsset() {
        if (this.asset && !this.asset.id.isNull()) {
            const serializer = new Serializer();
            const data = serializer.serializeClass(this, this.asset);
            const dataStr = JSON.stringify(data, null, 2);

            await fs.writeText(game.library.getAssetPath(this.asset.id), dataStr);

            // Best-effort keep asset record up-to-date (mirrors MaterialEditor).
            const record = game.library.getAssetRecordById(this.asset.id);
            if (record) {
                game.library.persistAsset({
                    id: this.asset.id,
                    path: record.path,
                    type: Class,
                    name: this.asset.name,
                    depends: this.asset.parent?.id && !this.asset.parent.id.isNull() ? [this.asset.parent.id] : []
                });
            }

            this.updateWindowState(`Class - ${this.asset.name}`);
            this.explorerTool.update();
        } else {
            return this.saveAssetAs();
        }
    }

    private async saveAssetAs() {
        let initialPath;

        if (this.asset && !this.asset.id.isNull()) {
            initialPath = game.library.resolveAssetPath(game.library.getAssetRecordById(this.asset.id)!);
        } else {
            initialPath = game.library.rootPath;
        }

        // Class assets are JSON; extension isn't enforced by the loader, but we follow the editor convention.
        const path = app.window.saveFileDialog(initialPath, [{
            name: 'Classes',
            extensions: 'hclass'
        }]);

        if (path === null) {
            return;
        }

        const libraryPath = fs.pathRelativeTo(path, game.library.rootPath);

        const copy = this.asset.clone();
        copy.id = new AssetID();
        copy.name = pathUtils.basename(path, '.hclass');

        if (fs.fileExists(path)) {
            const existingRecord = game.library.getAssetRecordByPath(libraryPath);
            if (existingRecord) {
                copy.id = existingRecord.id;
            }
        }

        // Serialize from current editor state.
        const serializer = new Serializer();
        const dataStr = JSON.stringify(serializer.serializeClass(this, copy), null, 2);
        await fs.writeText(path, dataStr);

        const record: AssetRecord = {
            id: copy.id,
            path: libraryPath,
            type: Class,
            name: copy.name,
            depends: this.asset.parent?.id && !this.asset.parent.id.isNull() ? [this.asset.parent.id] : []
        };

        game.library.persistAsset(record);

        this.asset = copy;
        this.updateWindowState(`Class - ${this.asset.name}`);
        this.explorerTool.update();
    }

    /** Load the serialized graph data for a method into the editor graph tool. */
    async loadMethod(method: ClassMethodData): Promise<void> {
        // Ensure we keep a copy in the editor state arrays.
        const idx = this.methodData.findIndex(m => m.name === method.name);
        if (idx === -1) {
            this.methodData.push(method);
        } else {
            this.methodData[idx] = method;
        }

        this.selectedMethodName = method.name;

        if (!method.graph) {
            // No graph recorded; start from a clean slate.
            this.nodeGraphTool.graph.clear();
            return;
        }

        const gs = new NodeGraphSerializer();
        await gs.deserializeGraph(
            method.graph,
            this.nodeGraphTool.graph,
            HypergraphGraph.nodeRegistry,
            Hypergraph.typeRegistry,
            HypergraphAttribute
        );

        // If the graph deserialized but ended up empty, seed it with a method-arguments node.
        if (this.nodeGraphTool.graph.isEmpty()) {
            this.nodeGraphTool.graph.addNode(new ClassMethodArgumentsNode({
                graph: this.nodeGraphTool.graph,
                name: 'Method Arguments',
            }));
        }
    }

    /** Load (or select) a property in the editor. (No graph today; stored for symmetry/future UI.) */
    async loadProperty(property: ClassPropertyData): Promise<void> {
        const idx = this.propertyData.findIndex(p => p.name === property.name);
        if (idx === -1) {
            this.propertyData.push(property);
        } else {
            this.propertyData[idx] = property;
        }
    }

    /**
     * Create a new *local* method on this class from an inherited signature.
     * The new method will shadow the inherited one.
     */
    overrideInheritedMethod(inherited: InheritedMember<ClassMethod>): void {
        const name = inherited.name;

        // Already overridden locally? (Shouldn't happen because the inspector de-dupes, but keep it safe.)
        if (this.asset.methods.some(m => m.name === name)) {
            this.selectedMethodName = name;
            this.explorerTool.update();
            return;
        }

        const member = inherited.member;

        this.asset.methods.push({
            name,
            returnType: member.returnType ?? voidType(),
            arguments: (member.arguments ?? []).map(a => ({
                name: a.name,
                type: a.type
            }))
        });

        // New method starts with an empty graph.
        this.nodeGraphTool.graph.clear();

        const methodData = this.serializer.serializeMethod(
            this,
            this.asset.methods.at(-1)!,
            undefined
        );

        // Ensure methodData signature matches asset signature.
        methodData.graph = undefined as any;

        this.methodData.push(methodData as any);
        this.selectedMethodName = name;

        this.explorerTool.update();
    }

    /**
     * Create a new *local* property on this class from an inherited signature.
     * The new property will shadow the inherited one.
     */
    overrideInheritedProperty(inherited: InheritedMember<ClassProperty>): void {
        const name = inherited.name;

        if (this.asset.properties.some(p => p.name === name)) {
            (this as any).selectedPropertyName = name;
            this.explorerTool.update();
            return;
        }

        const member = inherited.member;

        this.asset.properties.push({
            name,
            type: member.type ?? voidType(),
            // Copy the initialValue as-is; if the type changes later, serializer handles it.
            initialValue: member.initialValue
        });

        const propertyData = this.serializer.serializeProperty(this, this.asset.properties.at(-1)!);
        this.propertyData.push(propertyData as any);

        (this as any).selectedPropertyName = name;
        this.explorerTool.update();
    }
}

export async function classEditorLoader(id: AssetID): Promise<ClassEditor> {
    const editor = new ClassEditor({
        asset: (await game.library.loadAsset<Class>(Class, id)).asset!
    });

    await editor.initialize();

    try {
        const raw = JSON.parse(await fs.readText(game.library.getAssetPath(id)));
        const serializer = new Serializer();
        await serializer.deserializeClass(editor, raw);
    } catch (e) {
        console.error(`Failed to deserialize class: ${String(e)}`);
    }

    return editor;
}

export async function classEditorCreator(): Promise<ClassEditor> {
    const resolvedParentId: AssetID | null = await new Promise((resolve) => {
        const editor = game.editor!;

        editor.addModal(new ClassPickParentModal({
            id: 'ClassPickParentModal',
            container: editor,
            onCancel: () => resolve(null),
            onConfirm: (parentId) => resolve(parentId)
        }));
    });

    // If the user cancels, don't create an asset editor.
    if (!resolvedParentId) {
        // Match Editor.createAssetEditor's "null means aborted" convention.
        return null as any;
    }

    const parentId = resolvedParentId;

    const newClass: Class = new Class({
        name: 'NewClass',
        id: AssetID.Null,
        parent: await game.library.loadAsset<Class>(Class, parentId),
        script: {
            code: [
                `const parentCtor = await game.library.loadAsset(Class, new AssetID('${parentId.toString()}'));`,
                `export class NewActorClass extends parentCtor {}`
            ].join('\n')
        }
    });

    const editor = new ClassEditor({
        asset: newClass
    });

    await editor.initialize();

    return editor;
}
