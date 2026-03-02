import {Asset, AssetID, Texture, TextureType} from "../../assets";
import type {ConstructorType} from "../../types";
import {game} from "../../main";
import type {AssetRecord} from "../../library/Library";

export interface ThumbnailManagerOptions {
    cachePath: string;
    targetSize: IVec2;
}

export interface AssetThumbnailGenerator<T extends Asset> {
    generate(asset: T, targetSize: IVec2): Promise<Texture>;
}

export class ThumbnailManager {
    cachePath: string;
    targetSize: IVec2;

    static generatorRegistry: Map<ConstructorType<Asset>, AssetThumbnailGenerator<Asset>> = new Map();

    constructor(options: ThumbnailManagerOptions) {
        this.cachePath = options.cachePath;
        this.targetSize = options.targetSize;

        if (!fs.fileExists(this.cachePath)) {
            fs.createDirectory(this.cachePath);
        }
    }

    private getThumbnailCachePath(assetId: AssetID): string {
        return `${this.cachePath}/${assetId.toString()}.png`;
    }

    async loadThumbnailForAsset(assetId: AssetID, path: string): Promise<Texture> {
        return new Texture({
            id: AssetID.Null,
            name: `Thumbnail_${assetId.toString()}`,
            type: TextureType.Texture2D,
            image: await fs.readImage(path, {
                format: ImageFormat.eR8G8B8A8Srgb,
                mipLevels: -1
            }),
        });
    }

    async generateThumbnailForAsset(assetId: AssetID, path: string): Promise<Texture | null> {
        const record = game.library.getAssetRecordById(assetId);

        if (!record) {
            throw new Error(`ThumbnailManager: No asset record found for asset ID ${assetId.toString()}`);
        }

        console.log(`Generating thumbnail for asset ID ${assetId.toString()} of type ${record.type.name}`);

        console.log(`Record: ${JSON.stringify(record)}`);

        const generator = ThumbnailManager.getGeneratorByAssetType(record.type);

        if (!generator) {
            return null;
        }

        const asset = await game.library.loadAsset(record);

        console.log('Loaded asset for thumbnail generation', asset);

        const texture = await generator.generate(asset.asset!, this.targetSize);

        console.log('Generated thumbnail texture', texture);

        fs.writeImage(path, texture.image);

        return texture;
    }

    private thumbnailIsOutOfDate(assetId: AssetID, thumbnailMTime: number): boolean {
        const record = game.library.getAssetRecordById(assetId);

        if (!record) {
            throw new Error(`ThumbnailManager: No asset record found for asset ID ${assetId.toString()}`);
        }

        const assetPath = game.library.getAssetPath(assetId);
        const assetStat = fs.stat(assetPath);

        if (assetStat.modified > thumbnailMTime) {
            return true;
        }

        for (const depId of record.depends) {
            if (this.thumbnailIsOutOfDate(depId, thumbnailMTime)) {
                return true;
            }
        }

        return false;
    }

    async getThumbnailForAsset(assetId: AssetID): Promise<Texture | null> {
        const path = this.getThumbnailCachePath(assetId);

        if (!fs.fileExists(path)) {
            return await this.generateThumbnailForAsset(assetId, path);
        }

        const stat = fs.stat(path);

        if (this.thumbnailIsOutOfDate(assetId, stat.modified)) {
            return await this.generateThumbnailForAsset(assetId, path);
        }


        return this.loadThumbnailForAsset(assetId, path);
    }

    static registerGenerator<T extends Asset>(assetType: ConstructorType<T>, generator: AssetThumbnailGenerator<T>) {
        this.generatorRegistry.set(assetType, generator as AssetThumbnailGenerator<Asset>);
    }

    static generator<T extends Asset>(assetClass: ConstructorType<T>): (target: ConstructorType<AssetThumbnailGenerator<T>>) => ConstructorType<AssetThumbnailGenerator<T>> {
        return (target: ConstructorType<AssetThumbnailGenerator<T>>): ConstructorType<AssetThumbnailGenerator<T>> => {
            const gen = new target();
            ThumbnailManager.registerGenerator(assetClass, gen);

            return target;
        };
    }

    static getGeneratorByAssetType<T extends Asset>(assetType: ConstructorType<T>): AssetThumbnailGenerator<T> | null {
        if (!this.generatorRegistry.has(assetType)) {
            return null;
        }

        return this.generatorRegistry.get(assetType) as AssetThumbnailGenerator<T>;
    }
}