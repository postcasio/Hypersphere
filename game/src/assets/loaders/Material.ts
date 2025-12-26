import type {Loader} from "./Loader";

import {AssetID} from "../AssetID";
import {Material} from "../Material";
import {path} from "../../utils";
import {type AssetRecord, Library} from "../../library/Library";
import {schemaFromJSON, StructSchema} from "../../StructDesc";

import {z} from "zod";

export const MaterialTextureUniformSchema = z.object({
    name: z.string(),
    type: z.enum(['texture2D', 'textureCube']),
    defaultAsset: z.string().transform((val => new AssetID(val))),
});

export const MaterialDataSchema = z.object({
    name: z.string(),
    uniformsSchema: z.any().optional(),
    textureUniforms: z.array(MaterialTextureUniformSchema).optional(),
    fragmentShader: z.string().transform((val => Uint8Array.fromBase64(val).buffer)),
    graph: z.any().optional()
});

export type MaterialData = z.input<typeof MaterialDataSchema>;

@Library.loader(Material)
export class MaterialLoader implements Loader<Material> {
    async load(library: Library, assetRecord: AssetRecord): Promise<Material> {
        const assetPath = library.resolveAssetPath(assetRecord);
        const name = path.filename(assetPath);
        const text = await fs.readText(assetPath);
        const raw = JSON.parse(text);
        const matData = MaterialDataSchema.parse(raw);

        // fragmentShader stored as base64 -> Uint8Array (via schema transform)
        const fragmentShader = matData.fragmentShader;

        // uniformsSchema may be a JSON string produced by structToJSON; deserialize if present
        const uniformsSchema: StructSchema | undefined = matData.uniformsSchema ? schemaFromJSON(matData.uniformsSchema) as StructSchema : undefined;

        const mat = new Material({
            name,
            id: assetRecord.id,
            uniformsSchema: uniformsSchema,
            textureUniforms: matData.textureUniforms ?? [],
            fragmentShader: fragmentShader,
        });

        return mat;
    }
}
