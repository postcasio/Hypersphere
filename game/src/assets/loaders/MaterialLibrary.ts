import type {Loader} from "./Loader";
import {z} from "zod";

import {AssetID} from "../AssetID";
import {path} from "../../utils";
import {type AssetRecord, Library} from "../../library/Library";

import {MaterialLibrary, MaterialLibraryTree} from "../MaterialLibrary";
import {MaterialFunction} from "../MaterialFunction";
import {MaterialGraph} from "../../editor/subeditors/materials/node-graph/MaterialGraph";

const MaterialFunctionSerializedTypeSchema = z.object({
    id: z.string(),
    args: z.any()
});

const MaterialFunctionInlineSchema = z.object({
    id: z.string().transform(val => new AssetID(val)),
    name: z.string(),
    functionName: z.string(),
    inputs: z.array(z.object({
        name: z.string(),
        mangled: z.string(),
        type: MaterialFunctionSerializedTypeSchema,
        defaultValue: z.unknown().optional(),
    })).optional().default([]),
    outputs: z.array(z.object({
        name: z.string(),
        mangled: z.string(),
        type: MaterialFunctionSerializedTypeSchema,
    })),
    source: z.string(),
    includes: z.array(z.string()).optional().default([]),
    includeFunctions: z.array(z.string().transform(val => new AssetID(val))).optional().default([]),
    graph: z.any().optional(),
});

const MaterialLibraryTreeSchema: z.ZodType<any> = z.lazy(() => z.object({
    directories: z.record(z.string(), MaterialLibraryTreeSchema).optional(),
    functions: z.array(z.string()).optional(),
}));

export const MaterialLibraryDataSchema = z.object({
    name: z.string(),
    functions: z.array(MaterialFunctionInlineSchema),
    tree: MaterialLibraryTreeSchema.optional(),
});

export type MaterialLibraryData = z.input<typeof MaterialLibraryDataSchema>;

function instantiateType(serialized: { id: string; args: unknown }) {
    const ctor = MaterialGraph.typeRegistry.getById(new AssetID(serialized.id));
    if (!ctor) {
        throw new Error(`MaterialLibraryLoader: unknown type id ${serialized.id}`);
    }

    return new ctor(...(ctor as any).deserialize(serialized.args));
}

@Library.loader(MaterialLibrary)
export class MaterialLibraryLoader implements Loader<MaterialLibrary> {
    async load(library: Library, assetRecord: AssetRecord): Promise<MaterialLibrary> {
        const assetPath = library.resolveAssetPath(assetRecord);
        const name = path.filename(assetPath);

        const text = await fs.readText(assetPath);
        const raw = JSON.parse(text);
        const libData = MaterialLibraryDataSchema.parse(raw);

        const functions = libData.functions.map(fn => new MaterialFunction({
            id: fn.id,
            name: fn.name,
            functionName: fn.functionName,
            inputs: fn.inputs.map(i => ({
                name: i.name,
                mangled: i.mangled,
                type: instantiateType(i.type) as any,
                defaultValue: i.defaultValue as any,
            })),
            outputs: fn.outputs.map(o => ({
                name: o.name,
                mangled: o.mangled,
                type: instantiateType(o.type) as any,
            })),
            source: fn.source,
            includes: fn.includes,
            includeFunctions: fn.includeFunctions,
            graph: fn.graph,
        }));

        const tree = MaterialLibraryTree.fromData(libData.tree);

        // Back-compat: if the tree doesn't mention any function, build a flat one.
        if (tree.functions.length === 0 && tree.directories.size === 0) {
            tree.functions = functions.map(f => f.id);
        }

        return new MaterialLibrary({
            id: assetRecord.id,
            name,
            functions,
            tree,
        });
    }
}
