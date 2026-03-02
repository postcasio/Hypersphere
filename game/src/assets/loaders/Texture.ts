import type {Loader} from "./Loader";
import {Texture, TextureType} from "../Texture";
import {AssetID} from "../AssetID";
import {path} from "../../utils";
import {type AssetRecord, Library} from "../../library/Library";
import {z} from "zod";

export const TextureDataSchema = z.object({
    format: z.string().transform((val => ImageFormat[val as unknown as ImageFormat]! as unknown as ImageFormat)),
    type: z.string().transform((val => TextureType[val as unknown as TextureType])),
    mipLevels: z.number().optional(),
    dataAsset: z.string().transform((val => new AssetID(val))),
});

export class TextureLoader implements Loader<Texture> {
    async load(library: Library, assetRecord: AssetRecord): Promise<Texture> {
        console.log(`Loading texture asset: ${assetRecord.name} (${assetRecord.id.toString()}) from path: ${assetRecord.path}`)
        const assetPath = library.resolveAssetPath(assetRecord);
        const name = path.filename(assetPath);
        const text = await fs.readText(assetPath);
        const raw = JSON.parse(text);
        const texData = TextureDataSchema.parse(raw);

        console.log(`Parsed texture data`, texData);
        const tex = await Texture.createFromFile({
            name,
            id: assetRecord.id,
            path: library.getAssetPath(texData.dataAsset),
            type: texData.type,
            format: texData.format,
            mipLevels: texData.mipLevels ?? -1,
        });

        return tex;
    }
}