import {z} from "zod";

import {Class} from "../assets/Class";
import {AssetID, AssetRef} from "../assets";
import type {Library} from "../library/Library";
import {game} from "../main";

const AssetIdStringSchema = z.string();

const ClassHierarchyCacheNodeSchema: z.ZodType<{
    id: string;
    name: string;
    isNative: boolean;
    children: any[];
}> = z.lazy(() =>
    z.object({
        id: AssetIdStringSchema,
        name: z.string(),
        // Optional for a smoother upgrade path if a cache predates this field.
        isNative: z.boolean().optional().default(false),
        children: z.array(ClassHierarchyCacheNodeSchema),
    })
);

const ClassHierarchyCacheSchema = z.object({
    generatedAtMs: z.number(),
    roots: z.array(ClassHierarchyCacheNodeSchema),
});

export type ClassHierarchyCache = z.infer<typeof ClassHierarchyCacheSchema>;

export type ClassHierarchyTreeNode = {
    id: string;
    name: string;
    isNative: boolean;
    parentId: string | null;
    parent: ClassHierarchyTreeNode | null;
    children: ClassHierarchyTreeNode[];
    classAsset: AssetRef<Class>;
};

export class ClassHierarchy {
    private cacheFileName = ".classHierarchy.json";

    private nodesById: Map<string, ClassHierarchyTreeNode> = new Map();
    private roots: ClassHierarchyTreeNode[] = [];

    /**
     * Loads cached hierarchy data if present and valid; otherwise rebuilds from the library.
     */
    async loadOrRebuild(library: Library): Promise<void> {
        const cachePath = `${library.rootPath}/${this.cacheFileName}`;

        const cached = await this.tryLoadCache(cachePath);
        if (cached) {
            await this.applyCache(cached, library);
            return;
        }

        await this.rebuild(library);
        await this.saveCache(cachePath);
    }

    getRoots(): ClassHierarchyTreeNode[] {
        return this.roots;
    }

    getNode(id: AssetID | string): ClassHierarchyTreeNode | undefined {
        const key = typeof id === "string" ? id : id.toString();
        return this.nodesById.get(key);
    }

    getChildren(id: AssetID | string): ClassHierarchyTreeNode[] {
        const node = this.getNode(id);
        return node?.children ?? [];
    }

    async rebuild(library: Library): Promise<void> {
        // 1) Collect Class asset records.
        const classRecords = library.getAssetRecords()
            .filter((record) => record.type === Class);


        // 2) Load each actor class so we can read its parent reference.
        const loaded = await Promise.all(classRecords.map(async (record) => {
            const ref = await library.loadAsset<Class>(record);
            const asset = ref.asset;
            if (!asset) {
                throw new Error(`ClassHierarchy: Loaded ref had no asset for ${record.id.toString()}`);
            }

            return {
                id: record.id.toString(),
                name: record.name,
                parentId: asset.parent?.id?.toString() ?? null,
                isNative: record.path === "",
                classAsset: ref
            };
        }));

        // 3) Create runtime nodes and index.
        const nodesById = new Map<string, ClassHierarchyTreeNode>();
        for (const item of loaded) {
            nodesById.set(item.id, {
                id: item.id,
                name: item.classAsset.asset!.formatTypeName(),
                isNative: item.isNative,
                parentId: item.parentId,
                parent: null,
                children: [],
                classAsset: item.classAsset
            });
        }

        // 4) Wire parent/children links + gather roots.
        const roots: ClassHierarchyTreeNode[] = [];

        for (const node of nodesById.values()) {
            const parentId = node.parentId;
            if (!parentId) {
                roots.push(node);
                continue;
            }

            const parent = nodesById.get(parentId);
            if (!parent) {
                // Parent not found; treat as root.
                node.parentId = null;
                roots.push(node);
                continue;
            }

            // Avoid self-parenting.
            if (parent.id === node.id) {
                node.parentId = null;
                roots.push(node);
                continue;
            }

            node.parent = parent;
            parent.children.push(node);
        }

        // 5) Deterministic order.
        const sortNodesByName = (a: ClassHierarchyTreeNode, b: ClassHierarchyTreeNode) => {
            return (a.name ?? a.id).localeCompare(b.name ?? b.id);
        };

        const sortRecursively = (n: ClassHierarchyTreeNode) => {
            n.children.sort(sortNodesByName);
            for (const c of n.children) sortRecursively(c);
        };

        roots.sort(sortNodesByName);
        for (const r of roots) sortRecursively(r);

        // 6) Break obvious cycles (defensive): ensure every node is reachable once.
        // If we find an unreachable node (e.g., due to cycles), promote it to a root.
        const visited = new Set<string>();
        const visit = (n: ClassHierarchyTreeNode) => {
            if (visited.has(n.id)) return;
            visited.add(n.id);
            for (const c of n.children) visit(c);
        };
        for (const r of roots) visit(r);

        for (const node of nodesById.values()) {
            if (visited.has(node.id)) continue;
            // Detach from any parent that may participate in a cycle.
            if (node.parent) {
                node.parent.children = node.parent.children.filter((c) => c.id !== node.id);
            }
            node.parent = null;
            node.parentId = null;
            roots.push(node);
            visit(node);
        }

        roots.sort(sortNodesByName);

        this.nodesById = nodesById;
        this.roots = roots;
    }

    private async applyCache(cache: ClassHierarchyCache, library: Library) {
        const nodesById = new Map<string, ClassHierarchyTreeNode>();

        const buildRuntimeNode = async (
            raw: ClassHierarchyCache["roots"][number],
            parent: ClassHierarchyTreeNode | null
        ): Promise<ClassHierarchyTreeNode | null> => {
            const id = raw.id;

            // Defensive: if the cached tree has duplicate IDs, ignore later occurrences.
            if (nodesById.has(id)) return null;

            const node: ClassHierarchyTreeNode = {
                id,
                name: raw.name,
                isNative: raw.isNative,
                parentId: parent ? parent.id : null,
                parent,
                children: [],
                classAsset: await library.loadAsset(Class, new AssetID(id))
            };

            nodesById.set(id, node);

            for (const childRaw of raw.children) {
                const child = await buildRuntimeNode(childRaw, node);
                if (child) node.children.push(child);
            }

            return node;
        };

        const roots: ClassHierarchyTreeNode[] = [];
        for (const r of cache.roots) {
            const root = await buildRuntimeNode(r, null);
            if (root) roots.push(root);
        }

        // Sort deterministically (cache may already be sorted, but be safe).
        const sortNodesByName = (a: ClassHierarchyTreeNode, b: ClassHierarchyTreeNode) =>
            (a.name ?? a.id).localeCompare(b.name ?? b.id);

        const sortRecursively = (n: ClassHierarchyTreeNode) => {
            n.children.sort(sortNodesByName);
            for (const c of n.children) sortRecursively(c);
        };

        roots.sort(sortNodesByName);
        for (const r of roots) sortRecursively(r);

        this.nodesById = nodesById;
        this.roots = roots;
    }

    private async tryLoadCache(cachePath: string): Promise<ClassHierarchyCache | null> {
        try {
            const text = await fs.readText(cachePath);
            const raw = JSON.parse(text);
            const parsed = ClassHierarchyCacheSchema.safeParse(raw);
            if (!parsed.success) return null;
            return parsed.data;
        } catch {
            return null;
        }
    }

    private async saveCache(cachePath: string): Promise<void> {
        const toCacheNode = (node: ClassHierarchyTreeNode): ClassHierarchyCache["roots"][number] => {
            return {
                id: node.id,
                name: node.name,
                isNative: node.isNative,
                children: node.children.map(toCacheNode),
            };
        };

        const data: ClassHierarchyCache = {
            generatedAtMs: Date.now(),
            roots: this.roots.map(toCacheNode),
        };

        await fs.writeText(cachePath, JSON.stringify(data, null, 4));
    }
}
