import type {MaterialEditor} from "./MaterialEditor";
import { Serializer as GraphSerializer } from "../../node-graph/Serializer";
import {MaterialGraph} from "./node-graph/MaterialGraph";
import {type MaterialData, MaterialDataSchema} from "../../../assets/loaders/Material";
import {schemaToJSON
} from "../../../StructDesc";
import {MaterialAttribute} from "./node-graph/MaterialAttribute";
import {MaterialOutputNode} from "./node-graph/nodes/MaterialOutputNode";

export class Serializer {
    serializeMaterial(materialEditor: MaterialEditor): MaterialData {
        const gs = new GraphSerializer();
        const serializedGraph = gs.serializeGraph(materialEditor.graph, MaterialGraph.nodeRegistry, MaterialGraph.typeRegistry);

        return {
            name: materialEditor.asset.name,
            uniformsSchema: materialEditor.asset.uniformsSchema ? schemaToJSON(materialEditor.asset.uniformsSchema) : undefined,
            textureUniforms: materialEditor.asset.textureUniforms.map(u => ({
                name: u.name,
                type: u.type,
                defaultAsset: u.defaultAsset.toString()
            })),
            fragmentShader: materialEditor.asset.fragmentShader ? new Uint8Array(materialEditor.asset.fragmentShader).toBase64() : '',
            graph: serializedGraph
        };
    }

    async deserializeMaterial(materialEditor: MaterialEditor, data: unknown) {
        const materialData = MaterialDataSchema.parse(data);

        const gs = new GraphSerializer();

        await gs.deserializeGraph(
            materialData.graph,
            materialEditor.graph,
            MaterialGraph.nodeRegistry,
            MaterialGraph.typeRegistry,
            MaterialAttribute
        );

        materialEditor.outputNode = materialEditor.graph.nodes.find(n => n instanceof MaterialOutputNode)!;
    }
}