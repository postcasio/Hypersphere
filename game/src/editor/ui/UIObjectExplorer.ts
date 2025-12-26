import type {DragDropPayload} from "./DragDropPayload";

export interface UIObjectExplorerOptions<T> {
    id: string;
    viewMode?: UIObjectListMode;
    getChildren: (path: T[]) => Promise<UIObjectExplorerItem<T>[]>;
    onSelect?: (item: UIObjectExplorerItem<T>) => void;
    initialPath?: T[];
}

export interface UIObjectExplorerItem<T> {
    path: T[];
    icon?: UIIcon | UITexture;
    name: string;
    type: string;
    size: number;
    isDirectory: boolean;
    dragDropPayload?: DragDropPayload;
    dragChild?: UIWidget;
    getIcon?: () => Promise<UIIcon | UITexture>;
    contextMenu?: UIMenu;
}

export class UIObjectExplorer<T> extends UIContainer {
    path: T[];
    viewMode: UIObjectListMode;

    list: UIObjectList;

    getChildren: (path: T[]) => Promise<UIObjectExplorerItem<T>[]>;
    onSelect: (item: UIObjectExplorerItem<T>) => void;

    constructor(options: UIObjectExplorerOptions<T>) {
        super();

        this.viewMode = options.viewMode ?? UIObjectListMode.Icons;
        this.path = options.initialPath ?? [];
        this.getChildren = options.getChildren;
        this.onSelect = options.onSelect ?? (() => {
        });

        this.children.push(this.list = new UIObjectList({
            id: new UIID(options.id + '.ObjectList'),
            mode: this.viewMode,
            iconSize: new UVec2(64, 64),
            columns: [
                {header: 'Name', width: 200},
                {header: 'Type', width: 100},
                {header: 'Size', width: 100}
            ]
        }));

        this.populate();
    }

    async populate() {
        this.list.children = (await this.getChildren(this.path)).map(item => {
            const itemId = `ObjectExplorer.Item.${item.path.map(String).join('/')}`;
            const child = new UIObjectListItem({
                id: new UIID(itemId),
                label: item.name,
                icon: item.isDirectory ? UIIcon.Folder : (item.icon ?? UIIcon.VideoFile),
                contextMenu: item.contextMenu,
                onSelect: () => {
                    if (item.isDirectory) {
                        this.changePath(item.path);
                    } else {
                        this.onSelect?.(item);
                    }
                },
                ...(item.dragDropPayload && {
                    dragSource: {
                        id: itemId + '.DragSource',
                        enabled: true,
                        flags: UIDragDropFlags.SourceAllowNullID,
                        payloadType: item.dragDropPayload.type,
                        data: item.dragDropPayload.serialize(),
                        dragChild: item.dragChild
                    }
                })
            });
            if (item.getIcon) {
                item.getIcon().then(icon => {
                    child.icon = icon;
                });
            }
            return child;
        });
    }

    async changePath(newPath: T[]) {
        this.path = newPath;

        await this.populate();
    }

    setViewMode(mode: UIObjectListMode) {
        this.viewMode = mode;
        this.list.mode = mode;
    }

    navigateUp() {
        if (this.path.length === 0) {
            return;
        }

        const newPath = this.path.slice(0, this.path.length - 1);
        this.changePath(newPath);
    }

}