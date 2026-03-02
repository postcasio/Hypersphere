import {Asset} from "./Asset";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import type {MaterialFunction} from "./MaterialFunction";
import {MaterialLibraryLoader} from "./loaders/MaterialLibrary";

export interface MaterialLibraryDirectoryNodeData {
    /** Child folders keyed by folder name. */
    directories?: Record<string, MaterialLibraryDirectoryNodeData>;
    /** List of function asset IDs stored in this folder. */
    functions?: string[];
}

export class MaterialLibraryTree {
    directories: Map<string, MaterialLibraryTree> = new Map();
    functions: AssetID[] = [];

    static empty(): MaterialLibraryTree {
        return new MaterialLibraryTree();
    }

    static fromData(data?: MaterialLibraryDirectoryNodeData): MaterialLibraryTree {
        const node = new MaterialLibraryTree();
        if (!data) {
            return node;
        }

        for (const [name, child] of Object.entries(data.directories ?? {})) {
            node.directories.set(name, MaterialLibraryTree.fromData(child));
        }

        node.functions = (data.functions ?? []).map(id => new AssetID(id));

        return node;
    }

    toData(): MaterialLibraryDirectoryNodeData {
        const directories: Record<string, MaterialLibraryDirectoryNodeData> = {};
        for (const [name, child] of this.directories.entries()) {
            directories[name] = child.toData();
        }

        return {
            directories,
            functions: this.functions.map(id => id.toString())
        };
    }

    getNode(path: string[]): MaterialLibraryTree | undefined {
        let node: MaterialLibraryTree = this;
        for (const part of path) {
            const next = node.directories.get(part);
            if (!next) {
                return undefined;
            }
            node = next;
        }
        return node;
    }

    /** Ensures path exists and returns the node. */
    ensurePath(path: string[]): MaterialLibraryTree {
        let node: MaterialLibraryTree = this;
        for (const part of path) {
            let next = node.directories.get(part);
            if (!next) {
                next = new MaterialLibraryTree();
                node.directories.set(part, next);
            }
            node = next;
        }
        return node;
    }
}

export interface MaterialLibraryOptions {
    id: AssetID;
    name?: string;

    /** Material functions stored inline in this library file. */
    functions: MaterialFunction[];

    /** Directory tree describing where functions live in the explorer. */
    tree?: MaterialLibraryTree;
}

@Library.assetClassRegistry.register({
    id: new AssetID('9ce8bb3e-4136-4678-8a27-d3c4b1e0d7b3'),
    name: 'MaterialLibrary',
    description: 'A collection of MaterialFunction assets.',
    loader: new MaterialLibraryLoader(),
    icon: UIIcon.PhotoAlbum
})
export class MaterialLibrary extends Asset {
    functions: MaterialFunction[];
    tree: MaterialLibraryTree;

    constructor(options: MaterialLibraryOptions) {
        super(options.id, options.name ?? "UnnamedMaterialLibrary");
        this.functions = options.functions;

        // Legacy libraries may not have a tree yet.
        this.tree = options.tree ?? MaterialLibrary.buildDefaultTree(options.functions);
    }

    private static buildDefaultTree(functions: MaterialFunction[]): MaterialLibraryTree {
        const tree = MaterialLibraryTree.empty();
        tree.functions = functions.map(f => f.id);
        return tree;
    }

    getFunctionById(id: AssetID): MaterialFunction | undefined {
        return this.functions.find(f => f.id.equals(id));
    }

    /**
     * Given an explorer path, resolve it to a function.
     * Convention: leaf is the function id string.
     */
    getFunctionByPath(path: string[]): MaterialFunction | undefined {
        if (path.length === 0) {
            return undefined;
        }
        const leaf = path[path.length - 1]!;
        try {
            return this.getFunctionById(new AssetID(leaf));
        } catch {
            return undefined;
        }
    }

    dispose(): void {
        // No resources.
    }

    clone(): MaterialLibrary {
        return new MaterialLibrary({
            id: this.id,
            name: this.name,
            functions: this.functions.map(f => f.clone()),
            tree: MaterialLibraryTree.fromData(this.tree.toData())
        });
    }
}
