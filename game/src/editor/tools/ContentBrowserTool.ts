import type {EditorToolOptions} from "../Tool";
import {EditorTool} from "../Tool";
import {UIRadioButtonGroup} from "../ui/UIRadioButtonGroup";
import {UIObjectExplorer, type UIObjectExplorerItem} from "../ui/UIObjectExplorer";
import {game} from "../../main";
import {AssetDragDropPayload} from "../ui/AssetDragDropPayload";
import {type AssetRecord, Library} from "../../library/Library";
import {path as pathUtil} from "../../utils";
import {AssetID} from "../../assets";

export interface ContentBrowserToolOptions extends EditorToolOptions {
    onOpenAsset?: (assetRecord: AssetRecord) => void;
}

export class ContentBrowserTool extends EditorTool {
    container: UIScrollableContainer;
    toolbar: UIToolbar;
    objectExplorer: UIObjectExplorer<string>;
    showAllFiles: boolean = false;

    onOpenAsset?: (assetRecord: AssetRecord) => void;

    constructor(options: ContentBrowserToolOptions) {
        super(options);

        this.onOpenAsset = options.onOpenAsset;

        this.toolbar = new UIToolbar({
            children: [
                new UIButton({
                    id: 'up',
                    label: UIIcon.ArrowUpward,
                    onClick: () => {
                        this.objectExplorer.navigateUp();
                    }
                }),
                new UIRadioButtonGroup({
                    children: [
                        new UIButton({
                            id: 'Icons',
                            label: UIIcon.ViewCozy,
                        }),
                        new UIButton({
                            id: 'List',
                            label: UIIcon.List,
                        }),
                        new UIButton({
                            id: 'Details',
                            label: UIIcon.TableView,
                        })
                    ],
                    onChange: (selectedIndex) => {
                        this.objectExplorer.setViewMode([UIObjectListMode.Icons, UIObjectListMode.List, UIObjectListMode.Details][selectedIndex]!);
                    }
                }),
                new UICheckbox({
                    id: 'showAllFiles',
                    label: 'Show All Files',
                    checked: this.showAllFiles,
                    onChange: (checked) => {
                        this.showAllFiles = checked;
                        this.objectExplorer.populate();
                    }
                })
            ]
        });

        this.window.children.push(this.toolbar);

        // make a scrollable container and add it to the tool window
        this.container = new UIScrollableContainer({
            padding: new Vec2(8, 8)
        });

        // add the container as the single child of the window
        this.window.children.push(this.container);

        this.objectExplorer = new UIObjectExplorer({
            id: `${this.id}.ObjectExplorer`,
            viewMode: UIObjectListMode.Icons,
            getChildren: async (path) => this.getChildren(path),
            onSelect: item => this.open(item),
            initialPath: game.library.rootPath.split('/')
        });

        this.container.children.push(this.objectExplorer);
    }

    onRender() {
        // render the underlying window
        super.onRender();
    }

    private getChildren(path: string[]) {
        return fs.list(path.join('/')).map((entry): UIObjectExplorerItem<string> | null => {
            const asset = game.library.getAssetRecordByPath(this.getRelativePath(entry.path));

            if (!this.showAllFiles && !asset && !entry.isDirectory) {
                return null;
            }

            let icon: string = UIIcon.InsertDriveFile;
            if (entry.isDirectory) {
                icon = UIIcon.Folder;
            } else if (asset) {
                const assetTypeReg = Library.assetClassRegistry.getRegistrationByItem(asset.type);
                if (assetTypeReg && assetTypeReg.info.icon) {
                    icon = assetTypeReg.info.icon;
                }
            }

            const brick = new UIBrick({
                id: 'brick',
                left: new UIText({text: icon, fontSize: 32}),
                width: 220,
                children: [
                    new UIText({
                        text: pathUtil.filename((asset && Object.hasOwn(asset, 'path')) ? (asset as any).path : entry.filename),
                    }),
                    new UIText({
                        text: `${asset?.id.toString() ?? AssetID.Null.toString()}`,
                        fontSize: 10
                    })
                ]
            });

            const payload = asset ? new AssetDragDropPayload(asset.type!, asset.id) : null;

            console.log(`Creating asset payload for entry: ${entry.path}`, asset, payload);

            return {
                path: entry.path.split('/'),
                isDirectory: entry.isDirectory,
                icon: icon as UIIcon,
                name: entry.filename,
                type: entry.isDirectory ? 'Folder' : 'File',
                size: entry.size,
                ...(asset && {
                    dragDropPayload: payload!,
                    dragChild: brick
                }),
                contextMenu: this.createContextMenu(entry),
                getIcon: async () => {
                    if (asset) {
                        console.log(`Getting thumbnail for asset: ${asset.id}`);
                        const thumb = await this.editor.thumbnailManager.getThumbnailForAsset(asset.id);

                        if (thumb) {
                            const tex = thumb.getUITexture(0, new UVec2(64, 64));
                            tex.rounding = 8;
                            tex.border = true;
                            if (Object.hasOwn(asset, 'path')) {
                                tex.label = pathUtil.extension((asset as any).path).toUpperCase();
                            }
                            const brickTex = thumb.getUITexture(0, new UVec2(32, 32));
                            brickTex.rounding = 4;
                            brickTex.border = true;
                            brickTex.extent = new UVec2(32, 32);

                            brick.left = brickTex;
                            return tex;
                        }
                    }

                    return icon as UIIcon;
                }
            };
        }).filter(v => v !== null)
    }

    private open(item: UIObjectExplorerItem<string>) {
        const path = this.getRelativePath(item.path.join('/'));
        console.log(`Opening item: ${path}`);
        // implement opening logic here, e.g., open file in editor or navigate into folder

        const asset = game.library.getAssetRecordByPath(path)!;

        this.onOpenAsset?.(asset);
    }

    private getRelativePath(path: string) {
        return path.substring(game.library.rootPath.length + 1);
    }

    createContextMenu(entry: DirectoryEntry) {
        const menu = new UIMenu({
            id: new UIID(`${this.id}.ContextMenu`)
        });

        const asset = game.library.getAssetRecordByPath(this.getRelativePath(entry.path));
        if (asset) {
            menu.children.push(new UIMenuItem({
                label: 'Open',
                onClick: () => {
                    this.onOpenAsset?.(asset);
                }
            }));
        }

        return menu;
    }
}
