import type {ClassEditor} from "./ClassEditor";
import {
    type ClassData,
    ClassDataSchema,
    ClassLoader,
    ClassMethodDataSchema, type ClassPropertyData, ClassPropertyDataSchema
} from "../../../assets/loaders/Class";
import {type SerializedGraph, Serializer as GraphSerializer, serializeType} from "../../node-graph/Serializer";
import {HypergraphGraph} from "../../../hypergraph";
import type {HypergraphType} from "../../../hypergraph/types/HypergraphType";
import type {ConstructorType} from "../../../types";
import z from "zod";
import {AssetID, Class, type ClassMethod, type ClassProperty} from "../../../assets";
import {game} from "../../../main";
import {Hypergraph} from "../../../hypergraph/Hypergraph";

export class Serializer {
    /**
     * Serializes the editor's *current live* node graph.
     */
    serializeLiveGraph(editor: ClassEditor) {
        const gs = new GraphSerializer();
        return gs.serializeGraph(
            editor.nodeGraphTool.graph,
            HypergraphGraph.nodeRegistry,
            Hypergraph.typeRegistry
        );
    }

    serializeMethod(
        editor: ClassEditor,
        method: ClassMethod,
        graph?: SerializedGraph
    ): z.input<typeof ClassMethodDataSchema> {
        return {
            name: method.name,
            returnType: serializeType(method.returnType, Hypergraph.typeRegistry),
            arguments: method.arguments.map(a => ({
                name: a.name,
                type: serializeType(a.type, Hypergraph.typeRegistry)
            })),
            graph: graph ?? this.serializeLiveGraph(editor)
        };
    }

    /** Serialize a single property entry (pass-through today; kept for symmetry and future evolution). */
    serializeProperty(
        editor: ClassEditor,
        property: ClassProperty
    ): z.input<typeof ClassPropertyDataSchema> {
        return {
            name: property.name,
            type: serializeType(property.type, Hypergraph.typeRegistry),
            initialValue: property.type.serializeValue(property.initialValue)
        };
    }

    /** Deserialize a single method JSON entry into the runtime asset method shape. */
    deserializeMethodToAsset(method: z.input<typeof ClassMethodDataSchema>): ClassMethod {
        return {
            name: method.name,
            returnType: ClassLoader.getType(method.returnType),
            arguments: method.arguments.map(a => ({
                name: a.name,
                type: ClassLoader.getType(a.type)
            }))
        };
    }

    /** Deserialize a single property JSON entry into the runtime asset property shape. */
    deserializePropertyToAsset(property: ClassPropertyData): ClassProperty {
        const type = ClassLoader.getType(property.type);
        return {
            name: property.name,
            type,
            initialValue: type.deserializeValue(property.initialValue)
        };
    }

    serializeClass(editor: ClassEditor, copy: Class): ClassData {
        // Single live graph; it represents the selected method's graph.
        const serializedGraph = this.serializeLiveGraph(editor);

        const selectedName = editor.selectedMethodName;

        const methods = (editor.methodData ?? []).map((m, i) =>
            this.serializeMethod(editor, editor.asset.methods[i]!, m.graph)
        );

        const properties = (editor.propertyData ?? []).map(p => this.serializeProperty(editor, p as any));

        return {
            name: copy.name,
            script: editor.asset.classInfo as any,
            parent: editor.asset.parent?.id.toString(),
            parentType: editor.asset.parentType ? serializeType(editor.asset.parentType, Hypergraph.typeRegistry) : undefined,
            methods,
            properties,
        };
    }

    async deserializeClass(editor: ClassEditor, data: unknown): Promise<void> {
        const classData = ClassDataSchema.parse(data);

        editor.asset.name = classData.name ?? editor.asset.name;
        editor.asset.classInfo = classData.script as any;
        if (classData.parent) {
            editor.asset.parent = await game.library.loadAsset<Class>(Class, new AssetID(classData.parent));
        }
        else {
            editor.asset.parent = undefined;
        }

        if (classData.parentType) {
            editor.asset.parentType = ClassLoader.getType(classData.parentType);
        } else {
            editor.asset.parentType = undefined;
        }

        // Fill editor-side "JSON" state.
        editor.methodData = [...(classData.methods ?? [])];
        editor.propertyData = [...(classData.properties ?? [])];

        // Keep runtime asset state in sync (so inspector/editing works).
        editor.asset.methods = (editor.methodData ?? []).map(m => this.deserializeMethodToAsset(m as any));
        editor.asset.properties = (editor.propertyData ?? []).map(p => this.deserializePropertyToAsset(p as any));

        // Pick a selected method (first method by default) and load its graph.
        editor.nodeGraphTool.graph.clear();
        const first = editor.methodData[0];
        if (first) {
            await editor.loadMethod(first);
        } else {
            editor.selectedMethodName = undefined;
            editor.nodeGraphTool.graph.clear();
        }
    }
}
