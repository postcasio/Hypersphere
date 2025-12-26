import {Game} from "../Game";
import type {Layer} from "../Layer";
import {type Asset, AssetID, Texture, Material, Scene, MaterialLibrary} from "../assets";
import type {Subeditor} from "./subeditors/Subeditor";
import {materialEditorCreator, materialEditorLoader} from "./subeditors/materials/MaterialEditor";
import {sceneEditorCreator, sceneEditorLoader} from "./subeditors/scenes/SceneEditor";
import {materialLibraryEditorCreator, materialLibraryEditorLoader} from "./subeditors/material-libraries/MaterialLibraryEditor";
import {Color} from "../Color";
import {game} from "../main";
import type {EditorTool} from "./Tool";
import {BindlessDebuggerTool} from "./tools/BindlessDebuggerTool";
import {ContentBrowserTool} from "./tools/ContentBrowserTool";
import {type AssetRecord, Library} from "../library/Library";
import type {ConstructorType} from "../types";
import {DebugLogTool} from "./tools/DebugLogTool";
import {ThumbnailManager} from "./thumbnails/ThumbnailManager";
import './thumbnails/generators';
import {EditorModal} from "./Modal";

const assetEditorLoaders: Map<ConstructorType<Asset>, (id: AssetID) => Promise<Subeditor<Asset>>> = new Map();

assetEditorLoaders.set(Material, materialEditorLoader);
assetEditorLoaders.set(Scene, sceneEditorLoader);
assetEditorLoaders.set(MaterialLibrary, materialLibraryEditorLoader);

const assetEditorConstructors: Map<ConstructorType<Asset>, () => Promise<Subeditor<Asset>>> = new Map();

assetEditorConstructors.set(Material, materialEditorCreator);
assetEditorConstructors.set(Scene, sceneEditorCreator);
assetEditorConstructors.set(MaterialLibrary, materialLibraryEditorCreator);

function getAssetCreateMenuLabel(assetType: ConstructorType<Asset>): string {
    return assetType.name;
}

export class Editor implements Layer {
    windows: { window: UIWindow; onRender(): void; onDestroy?(): void }[] = [];
    /**
     * Windows that should render after everything else (typically modal/popups).
     * Keep them separate so their draw order is always last.
     */
    modals: EditorModal[] = [];
    editors: Subeditor<Asset>[] = [];
    tools: EditorTool[] = [];

    rootWindow!: UIWindow;
    private rootWindowWrapper!: { window: UIWindow; onRender(): void };

    debugLogTool!: DebugLogTool;

    blackTexture!: Texture;
    dockingId: UIID = new UIID('GlobalDocking');

    library!: Library;

    thumbnailManager: ThumbnailManager = new ThumbnailManager({
        cachePath: 'assets/.thumbnails',
        targetSize: new Vec2(256, 256)
    });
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

        if (!(assetEditorLoaders.has(assetType))) {
            console.error(`No editor loader for asset type ${assetType.name}`);
            return null;
        }

        const loader = assetEditorLoaders.get(assetType)!;

        const assetEditor = await loader(id);

        if (!assetEditor) {
            console.error(`Failed to load asset editor for asset type ${assetType.name}}`);
            return null;
        }

        this.editors.push(assetEditor);
        return assetEditor;
    }

    async createAssetEditor<
        T extends ConstructorType<Asset>>(
        assetType: T
    ): Promise<Subeditor<Asset> | null> {
        if (!(assetEditorConstructors.has(assetType))) {
            console.error(`No editor constructor for asset type ${assetType.name}`);
            return null;
        }

        if (this.creatingAssetEditors.has(assetType)) {
            return null;
        }

        this.creatingAssetEditors.add(assetType);

        const constructor = assetEditorConstructors.get(assetType)!;

        const assetEditor = await constructor();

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
        this.library = new Library('assets');
        await this.library.loadData('library.json');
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

        this.tools.push(this.debugLogTool = new DebugLogTool({
            title: "Debug Log",
            editor: this
        }));

        const _log = console.log.bind(console);
        console.log = (...args: any[]) => {
            this.debugLogTool.addEntry(args.map(String).join(' '));
            _log(String(args[0]));
        }
        const _warn = console.warn.bind(console);
        console.warn = (...args: any[]) => {
            this.debugLogTool.addEntry(args.map(String).join(' '));
            _warn(String(args[0]));
        }
        const _error = console.error.bind(console);
        console.error = (...args: any[]) => {
            this.debugLogTool.addEntry(args.map(String).join(' '));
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

        // Render modal/overlay windows last so they stay on top.
        for (const modal of this.modals) {
            modal.onRender();
        }

        this.modals = this.modals.filter(modal => modal.window.open);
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
        const createMenuChildren = Array.from(assetEditorConstructors.keys())
            .map((assetType) => ({
                assetType,
                label: getAssetCreateMenuLabel(assetType),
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
}