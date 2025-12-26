import type {MaterialLibraryEditor} from "../MaterialLibraryEditor";
import {SubeditorTool, type SubeditorToolOptions} from "../../SubeditorTool";
import type {MaterialFunction} from "../../../../assets";
import {MaterialLibraryTree} from "../../../../assets/MaterialLibrary";
import {UIObjectExplorer, type UIObjectExplorerItem} from "../../../ui/UIObjectExplorer";
import {UIRadioButtonGroup} from "../../../ui/UIRadioButtonGroup";

export interface MaterialLibraryExplorerToolOptions extends SubeditorToolOptions<MaterialLibraryEditor> {
    onSelectFunction?: (fn?: MaterialFunction) => void;
}

export class MaterialLibraryExplorerTool extends SubeditorTool<MaterialLibraryEditor> {
    explorer: UIObjectExplorer<string>;
    onSelectFunction?: (fn?: MaterialFunction) => void;

    constructor(options: MaterialLibraryExplorerToolOptions) {
        super(options);

        this.onSelectFunction = options.onSelectFunction;

        this.explorer = new UIObjectExplorer<string>({
            id: `${this.id}.Explorer`,
            viewMode: UIObjectListMode.Icons,
            getChildren: async (path: string[]) => this.getChildren(path),
            onSelect: (item: UIObjectExplorerItem<string>) => {
                const fn = this.subeditor.asset.getFunctionByPath(item.path);
                this.onSelectFunction?.(fn ?? undefined);
            }
        });

        const toolbar = new UIToolbar({
            children: [
                new UIButton({
                    id: `${this.id}.Up`,
                    label: UIIcon.ArrowUpward,
                    onClick: () => this.explorer.navigateUp()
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
                        this.explorer.setViewMode([UIObjectListMode.Icons, UIObjectListMode.List, UIObjectListMode.Details][selectedIndex]!);
                    }
                }),
            ]
        });

        this.window.children.push(toolbar);


        this.window.children.push(this.explorer);
    }

    private async getChildren(path: string[]) {
        const tree = this.subeditor.asset.tree ?? MaterialLibraryTree.empty();
        const node = tree.getNode(path);

        if (!node) {
            return [];
        }

        const items: UIObjectExplorerItem<string>[] = [];

        // directories
        for (const [name] of node.directories.entries()) {
            items.push({
                path: [...path, name],
                name,
                type: 'Directory',
                size: 0,
                isDirectory: true,
            });
        }

        // functions (files)
        for (const fnId of node.functions) {
            const fn = this.subeditor.asset.getFunctionById(fnId);
            if (!fn) {
                continue;
            }

            items.push({
                path: [...path, fnId.toString()],
                name: fn.name,
                type: 'Function',
                size: 0,
                isDirectory: false,
                icon: UIIcon.Functions,
            });
        }

        // sort: dirs first then name
        items.sort((a, b) => {
            if (a.isDirectory !== b.isDirectory) {
                return a.isDirectory ? -1 : 1;
            }
            return a.name.localeCompare(b.name);
        });

        return items;
    }
}
