import type {MaterialLibraryEditor} from "./MaterialLibraryEditor";
import {
    type MaterialLibraryData,
    MaterialLibraryDataSchema
} from "../../../assets/loaders/MaterialLibrary";
import {MaterialLibraryTree} from "../../../assets";
import {MaterialGraph} from "../materials/node-graph/MaterialGraph";
import type {ConstructorType} from "../../../types";
import type {MaterialValueType} from "../materials/node-graph/types/MaterialValueType";
import type {Value} from "../../node-graph/Value";

export class Serializer {
    private serializeType(type: MaterialValueType) {
        const typeId = MaterialGraph.typeRegistry.getId(type.constructor as ConstructorType<MaterialValueType>);
        if (!typeId) {
            throw new Error(`MaterialLibrary.Serializer: type not registered: ${type.constructor.name}`);
        }

        return {
            id: typeId.toString(),
            args: type.serialize()
        };
    }

    private deserializeType(raw: { id: string; args: unknown }): MaterialValueType {
        const ctor = MaterialGraph.typeRegistry.getById(raw.id as any);
        if (!ctor) {
            throw new Error(`MaterialLibrary.Serializer: unknown type id ${raw.id}`);
        }

        return new ctor(...(ctor as any).deserialize(raw.args)) as any;
    }

    serializeLibrary(libraryEditor: MaterialLibraryEditor): MaterialLibraryData {
        // Persist current selection's graph edits back into the asset before saving.
        if (libraryEditor.selectedFunction) {
            libraryEditor.selectedFunction.graph = libraryEditor.functionTool.serializeSelectedFunctionGraph();
        }

        return {
            name: libraryEditor.asset.name,
            tree: libraryEditor.asset.tree.toData(),
            functions: libraryEditor.asset.functions.map(fn => ({
                // NOTE: The on-disk format stores this as a string; the loader schema transforms it to AssetID.
                id: fn.id.toString(),
                name: fn.name,
                functionName: fn.functionName,
                inputs: fn.inputs.map(i => ({
                    name: i.name,
                    mangled: i.mangled,
                    type: this.serializeType(i.type),
                    defaultValue: i.type.serializeValue(i.defaultValue ?? i.type.getDefaultValue()),
                })),
                outputs: fn.outputs.map(o => ({
                    name: o.name,
                    mangled: o.mangled,
                    type: this.serializeType(o.type),
                })),
                source: fn.source,
                includes: fn.includes,
                includeFunctions: fn.includeFunctions.map(id => id.toString()),
                graph: fn.graph,
            }))
        };
    }

    async deserializeLibrary(libraryEditor: MaterialLibraryEditor, data: unknown) {
        const libData = MaterialLibraryDataSchema.parse(data);

        // Apply loaded function data onto the already-loaded asset instance.
        // We match by id to avoid reordering and to support future partial loads.
        for (const loadedFn of libData.functions) {
            const existing = libraryEditor.asset.getFunctionById(loadedFn.id);
            if (!existing) {
                continue;
            }

            existing.name = loadedFn.name;
            existing.functionName = loadedFn.functionName;
            existing.inputs = loadedFn.inputs.map(i => {
                const deserializedType = this.deserializeType(i.type as any);

                return {
                    name: i.name,
                    mangled: i.mangled,
                    type: deserializedType,
                    defaultValue: deserializedType.deserializeValue(i.defaultValue) as Value<MaterialValueType>,
                }
            });
            existing.outputs = loadedFn.outputs.map(o => ({
                name: o.name,
                mangled: o.mangled,
                type: this.deserializeType(o.type as any),
            }));
            existing.source = loadedFn.source;
            existing.includes = loadedFn.includes;
            existing.includeFunctions = loadedFn.includeFunctions;
            existing.graph = loadedFn.graph;
        }

        // Update tree if present.
        if (libData.tree) {
            libraryEditor.asset.tree = MaterialLibraryTree.fromData(libData.tree);
        }

        // If a function is selected, re-apply it so the tool rebuilds the graph widget.
        if (libraryEditor.selectedFunction) {
            libraryEditor.setSelectedFunction(libraryEditor.selectedFunction);
        }

        libraryEditor.explorerTool.explorer.populate();
    }
}
