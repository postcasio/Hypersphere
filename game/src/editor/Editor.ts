import {Game} from "../Game";
import type {Layer} from "../Layer";
import {type Asset, AssetID, Class, Material, Texture} from "../assets";
import type {Subeditor} from "./subeditors/Subeditor";
import {Color} from "../Color";
import {game} from "../main";
import type {EditorTool} from "./Tool";
import {BindlessDebuggerTool} from "./tools/BindlessDebuggerTool";
import {ContentBrowserTool} from "./tools/ContentBrowserTool";
import {type AssetRecord, Library} from "../library/Library";
import type {ConstructorType} from "../types";
import {ConsoleTool} from "./tools/ConsoleTool";
import {ThumbnailManager} from "./thumbnails/ThumbnailManager";
import './thumbnails/generators';
import {EditorModal, type ModalContainer} from "./Modal";
import {AssetEditorRegistry} from "./AssetEditorRegistry";
import {ClassHierarchy} from "./ClassHierarchy";
import {ClassHierarchyTool} from "./tools/ClassHierarchyTool";
import {applyBuiltinEditorProperties} from "./editor-properties/builtins";

export class Editor implements Layer, ModalContainer {
    windows: { window: UIWindow; onRender(): void; onDestroy?(): void }[] = [];

    editors: Subeditor<Asset>[] = [];
    tools: EditorTool[] = [];

    rootWindow!: UIWindow;
    private rootWindowWrapper!: { window: UIWindow; onRender(): void };

    debugLogTool!: ConsoleTool;

    blackTexture!: Texture;
    dockingId: UIID = new UIID('GlobalDocking');

    library!: Library;
    classHierarchy: ClassHierarchy = new ClassHierarchy();

    thumbnailManager: ThumbnailManager = new ThumbnailManager({
        cachePath: 'assets/.thumbnails',
        targetSize: new Vec2(256, 256)
    });

    static assetEditorRegistry: AssetEditorRegistry = new AssetEditorRegistry();

    private creatingAssetEditors: Set<ConstructorType<Asset>> = new Set();

    async loadAssetEditor<
        T extends ConstructorType<Asset>>(
        assetType: T, id: AssetID
    ): Promise<Subeditor<Asset> | null> {
        for (const editor of this.editors) {
            if (editor.asset.id.equals(id)) {
                editor.bringToFront();
                return editor;
            }
        }

        console.log(`Loading asset editor for asset type ${assetType.name} with ID ${id.toString()}`);

        const reg = Editor.assetEditorRegistry.getRegistrationByAssetClass(assetType);

        if (!reg) {
            console.error(`No editor loader for asset type ${assetType.name}`);
            return null;
        }

        console.log(`Found editor registration for asset type ${assetType.name}`);

        try {
            const assetEditor = await reg.info.load(id);

            if (!assetEditor) {
                console.error(`Failed to load asset editor for asset type ${assetType.name}}`);
                return null;
            }

            console.log(`Loaded asset editor for asset type ${assetType.name}`);

            this.editors.push(assetEditor);
            return assetEditor;
        } catch (e) {
            console.error(`Failed to load asset editor for asset type ${assetType.name}: ${String(e)}`);
            return null;
        }

    }

    async createAssetEditor<
        T extends ConstructorType<Asset>>(
        assetType: T
    ): Promise<Subeditor<Asset> | null> {
        const reg = Editor.assetEditorRegistry.getRegistrationByAssetClass(assetType);

        if (!reg) {
            console.error(`No editor creator for asset type ${assetType.name}`);
            return null;
        }

        if (this.creatingAssetEditors.has(assetType)) {
            return null;
        }

        this.creatingAssetEditors.add(assetType);

        const assetEditor = await reg.info.create();

        if (!assetEditor) {
            console.error(`Failed to load asset editor for asset type ${assetType.name}}`);
            this.creatingAssetEditors.delete(assetType);
            return null;
        }

        this.editors.push(assetEditor);
        this.creatingAssetEditors.delete(assetType);
        return assetEditor;
    }

    async onAttach(game: Game) {
        applyBuiltinEditorProperties();

        this.library = new Library('assets');
        await this.library.loadData('library.json');
        await this.classHierarchy.loadOrRebuild(this.library);
        game.setLibrary(this.library);

        this.library.startWatching();

        this.blackTexture = Texture.createFromColor({
            name: "EditorBackground",
            id: new AssetID(),
            color: Color.WHITE,
            extent: new UVec2(1, 1),
            mipLevels: 1,
            format: ImageFormat.eR8G8B8A8Unorm
        });

        game.renderContext.updatePresentTexture(this.blackTexture);

        this.rootWindow = new UIWindow({
            id: new UIID('EditorLayerRootWindow'),
            title: 'Root',
            flags:
                UIWindowFlags.NoTitleBar |
                UIWindowFlags.NoCollapse |
                UIWindowFlags.NoMove |
                UIWindowFlags.NoResize |
                UIWindowFlags.NoBringToFrontOnFocus |
                UIWindowFlags.NoBackground |
                UIWindowFlags.NoNavFocus,
            fullScreen: true,
            alwaysOpen: true,
            dockSpace: true,
            dockSpaceId: new UIID('GlobalDockingContainer'),
            dockSpaceFlags: UIDockNodeFlags.None,
            dockSpaceWindowClass: new UIWindowClass({
                classId: this.dockingId,
                dockingAllowUnclassed: false,
                dockingAlwaysTabBar: true
            }),
            menuBar: this.createMainMenu()
        });

        this.rootWindowWrapper = {
            window: this.rootWindow,
            onRender: () => this.rootWindow.render()
        };

        this.windows.push(this.rootWindowWrapper);


        this.tools.push(new BindlessDebuggerTool({
            title: "Bindless Texture Debugger",
            editor: this
        }));

        // add Content Browser tool
        this.tools.push(new ContentBrowserTool({
            title: "Content Browser",
            editor: this,
            onOpenAsset: (assetRecord: AssetRecord) => {
                this.loadAssetEditor(assetRecord.type, assetRecord.id);
            }
        }));

        // add Class Hierarchy tool
        this.tools.push(new ClassHierarchyTool({
            title: "Class Hierarchy",
            editor: this,
            onSelectClass: (node) => {
                if (!node.isNative) {
                    try {
                        this.loadAssetEditor(Class, new AssetID(node.id));
                    } catch {
                        // ignore invalid IDs
                    }
                }
            }
        }));

        this.tools.push(this.debugLogTool = new ConsoleTool({
            editor: this
        }));

        const _log = console.log.bind(console);
        console.log = (...args: any[]) => {
            this.debugLogTool.addEntry(...args);
            _log(String(args[0]));
        }
        const _warn = console.warn.bind(console);
        console.warn = (...args: any[]) => {
            this.debugLogTool.addEntry(...args);
            _warn(String(args[0]));
        }
        const _error = console.error.bind(console);
        console.error = (...args: any[]) => {
            this.debugLogTool.addEntry(...args);
            _error(String(args[0]));
        }
        console.log("Editor initialized");
        // await this.loadAssetEditor(Scene, 'assets/scenes/default.scene');
        await this.loadAssetEditor(Material, new AssetID('00000000-0000-0000-0000-000000000003'));
        // await this.createAssetEditor(Material);
    }

    onDetach(game: Game): void {
        for (const editor of this.editors) {
            editor.onDestroy();
        }

        for (const tool of this.tools) {
            tool.onDestroy();
        }
    }

    onRender(): void {
        for (const window of this.windows) {
            window.onRender();
        }

        this.windows = this.windows.filter(w => w.window.open);

        for (const editor of this.editors) {
            editor.onRender();
        }

        this.editors = this.editors.filter(editor => editor.rootWindow.open);

        for (const tool of this.tools) {
            tool.onRender();
        }

        this.tools = this.tools.filter(tool => tool.window.open);

        this.rootWindow.children = this.rootWindow.children.filter(child => {
            if (child instanceof EditorModal) {
                return child.popup.open;
            }
            return true;
        });
    }

    onUpdate(deltaTime: number): void {
        this.library.processWatchEvents();

        for (const editor of this.editors) {
            editor.onUpdate(deltaTime);
        }
    }

    onSwapChainInvalidated() {
        game.renderContext.updatePresentTexture(this.blackTexture);

        for (const editor of this.editors) {
            editor.onSwapChainInvalidated();
        }
    }

    createMainMenu() {
        const createMenuChildren = Array.from(Editor.assetEditorRegistry.getRegistrations())
            .map((reg) => ({
                assetType: reg.info.assetClass,
                label: reg.info.assetClass.name,
            }))
            .sort((a, b) => {
                const la = a.label.toLocaleLowerCase();
                const lb = b.label.toLocaleLowerCase();
                if (la !== lb) return la < lb ? -1 : 1;
                return a.assetType.name.localeCompare(b.assetType.name);
            })
            .map(({assetType, label}) =>
                new UIMenuItem({
                    label,
                    onClick: () => {
                        this.createAssetEditor(assetType)
                            .catch((e) => console.error(`Failed to create asset editor for ${assetType.name}: ${String(e)}`));
                    }
                })
            );

        return new UIMenuBar({
            mainMenu: true,
            children: [
                new UIMenu({
                    id: new UIID('Editor.MainMenu.Hypersphere'),
                    label: 'Hypersphere',
                    children: [
                        new UIMenuItem({
                            label: 'Exit',
                            onClick: () => {
                                console.log('exit..');
                            }
                        })
                    ]
                }),
                new UIMenu({
                    id: new UIID('Editor.MainMenu.Assets'),
                    label: 'Assets',
                    children: [
                        new UIMenuItem({
                            label: 'Import Asset',
                            onClick: () => {
                                console.log('Import Asset clicked');
                            }
                        }),
                        new UIMenu({
                            id: new UIID('Editor.MainMenu.Assets.Create'),
                            label: 'Create',
                            children: createMenuChildren.length > 0
                                ? createMenuChildren
                                : [new UIMenuItem({label: 'No creatable assets'})]
                        })
                    ]
                })
            ]
        });
    }

    addModal(modal: EditorModal): void {
        this.rootWindow.children.push(modal);
    }
}