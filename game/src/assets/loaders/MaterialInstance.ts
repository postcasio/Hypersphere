import type {Loader} from "./Loader";
import {AssetID} from "../AssetID";
import {MaterialInstance} from "../MaterialInstance";
import {Material} from "../Material";
import {path} from "../../utils";
import {type AssetRecord, Library} from "../../library/Library";
import {z} from "zod";

export const MaterialInstanceDataSchema = z.object({
    name: z.string().optional(),
    baseMaterial: z.string().transform((val) => new AssetID(val)),
    uniformOverrides: z.record(z.string(), z.any()).optional(),
    textureOverrides: z.record(z.string(), z.string().transform((val) => new AssetID(val))).optional(),
});

export type MaterialInstanceData = z.input<typeof MaterialInstanceDataSchema>;

export class MaterialInstanceLoader implements Loader<MaterialInstance> {
    async load(library: Library, assetRecord: AssetRecord): Promise<MaterialInstance> {
        const assetPath = library.resolveAssetPath(assetRecord);
        const name = path.filename(assetPath);
        const text = await fs.readText(assetPath);
        const raw = JSON.parse(text);
        const data = MaterialInstanceDataSchema.parse(raw);

        // Load the base material
        const materialRef = await library.loadAsset(Material, data.baseMaterial);
        const material = materialRef.asset!;

        // Create the instance
        const instance = new MaterialInstance({
            id: assetRecord.id,
            name: data.name ?? name,
            material
        });

        // Initialize GPU resources
        await instance.initialize();

        // Apply uniform overrides if provided
        if (data.uniformOverrides && instance.uniforms) {
            for (const [key, value] of Object.entries(data.uniformOverrides)) {
                if (key in instance.uniforms) {
                    (instance.uniforms as any)[key] = value;
                }
            }
            instance.markDirty();
        }

        // Apply texture overrides if provided
        if (data.textureOverrides) {
            for (const [name, textureId] of Object.entries(data.textureOverrides)) {
                await instance.setTexture(name, textureId);
            }
        }

        return instance;
    }
}
