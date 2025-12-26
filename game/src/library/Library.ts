import {AssetID, Asset} from "../assets";
import type {ConstructorType} from "../types";
import {z} from "zod";
import type {Loader} from "../assets/loaders/Loader";
import {AssetRef} from "../assets/AssetRef";


const AssetRecordSchema = z.object({
    id: z.string().transform((val) => new AssetID(val)),
    type: z.string().transform((val) => Library.getAssetClassByName(val)!),
    path: z.string(),
    depends: z.optional(z.array(z.string().transform((val) => new AssetID(val)))),
});

export type AssetRecord = z.output<typeof AssetRecordSchema>;

const LibraryDataSchema = z.object({
    assets: z.array(AssetRecordSchema)
});

export type LibraryData = z.infer<typeof LibraryDataSchema>;

export class Library {
    rootPath: string;

    knownAssets: Map<string, AssetRecord> = new Map();
    loadedAssets: Map<string, WeakRef<AssetRef>> = new Map();
    inFlightAssets: Map<string, Promise<AssetRef>> = new Map();

    static assetClassRegistry: Map<string, ConstructorType<Asset>> = new Map();
    static loaderRegistry: Map<ConstructorType<Asset>, Loader<Asset>> = new Map();

    watcher?: FileWatcher;

    static registerAssetClass<T extends Asset>(assetClass: ConstructorType<T>): void {
        console.log(`Registering asset class: ${assetClass.name}`);

        if (Library.assetClassRegistry.has(assetClass.name)) {
            console.warn(`Asset class ${assetClass.name} is already registered.`);
            return;
        }

        Library.assetClassRegistry.set(assetClass.name, assetClass);
    }

    static getAssetClassByName(name: string): ConstructorType<Asset> | undefined {
        return Library.assetClassRegistry.get(name);
    }

    static registerLoader<T extends Asset>(assetClass: ConstructorType<T>, loader: Loader<T>): void {
        console.log(`Registering loader for asset class: ${assetClass.name}`);
        Library.loaderRegistry.set(assetClass, loader);
    }

    static getLoaderByAssetClass<T extends Asset>(assetClass: ConstructorType<T>): Loader<T> | undefined {
        return Library.loaderRegistry.get(assetClass) as Loader<T> | undefined;
    }

    constructor(rootPath: string) {
        this.rootPath = rootPath;

        console.log(`Library initialized with root path: ${this.rootPath}`);
    }

    startWatching() {
        this.watcher = new FileWatcher({
            onEvent: (dir: string, filename: string, action: FileWatchAction, oldFilename: string) => {
                console.log(`File action ${action} (filename=${filename}, dir=${dir}, oldFilename=${oldFilename})`);
            }
        })

        this.watcher.addWatch(this.rootPath, true);

        this.watcher.start();

        console.log('Watch started');
    }

    processWatchEvents() {
        this.watcher?.processEvents();
    }

    static asset<T extends ConstructorType<Asset>>(target: T): T {
        Library.registerAssetClass(target);

        return target;
    }

    static loader<T extends Asset>(assetClass: ConstructorType<T>): (target: ConstructorType<Loader<T>>) => ConstructorType<Loader<T>> {
        return (target: ConstructorType<Loader<T>>): ConstructorType<Loader<T>> => {
            const loader = new target();
            Library.registerLoader(assetClass, loader);

            return target;
        };
    }


    async loadData(dataPath: string): Promise<void> {
        const text = await fs.readText(`${this.rootPath}/${dataPath}`);
        let raw: unknown;
        try {
            raw = JSON.parse(text);
        } catch (err) {
            console.error(`Failed to parse JSON from ${dataPath}: ${String(err)}`);
            throw err;
        }

        const result = LibraryDataSchema.safeParse(raw);
        if (!result.success) {
            console.error(`Library data at ${dataPath} failed validation: ${JSON.stringify(result.error.format())}`);
            throw new Error(`Invalid library data: ${dataPath}`);
        }

        const data = result.data;

        // Populate knownAssets map from validated data
        this.knownAssets.clear();
        for (const a of data.assets) {
            // Cast id to AssetID — schema validated it's a string
            this.knownAssets.set(a.id.toString(), {
                id: a.id,
                type: a.type,
                path: a.path,
                depends: a.depends?.slice() ?? [],
            });
        }
    }

    // Overload: accept an AssetRecord directly
    async loadAsset<T extends Asset>(record: AssetRecord): Promise<AssetRef<T>>;
    // Overload: accept an asset class and an AssetID (existing signature)
    async loadAsset<T extends Asset>(type: ConstructorType<T>, assetId: AssetID): Promise<AssetRef<T>>;
    // Implementation handling both overloads
    loadAsset<T extends Asset>(typeOrRecord: ConstructorType<T> | AssetRecord, assetId?: AssetID): Promise<AssetRef<T>> {
        // If first arg is an asset constructor (class), handle as (type, assetId)
        let record: AssetRecord | undefined;

        if (typeof typeOrRecord === 'function' && (typeOrRecord as any).prototype instanceof Asset) {
            if (!assetId) {
                throw new Error('Asset ID is required when calling loadAsset with an asset class.');
            }

            record = this.knownAssets.get(assetId.toString());
        } else {
            record = typeOrRecord as AssetRecord;
        }

        if (!record) {
            throw new Error(`Asset not found: ${assetId}`);
        }

        if (this.inFlightAssets.has(record.id.toString())) {
            return this.inFlightAssets.get(record.id.toString())! as Promise<AssetRef<T>>;
        }

        const promise = new Promise<AssetRef<T>>((resolve, reject) => {
            if (this.loadedAssets.has(record.id.toString())) {
                const weakRef = this.loadedAssets.get(record.id.toString())!;
                const assetRef = weakRef.deref();
                if (assetRef) {
                    resolve(assetRef as AssetRef<T>);
                }
            }

            const loader = Library.getLoaderByAssetClass(record.type);

            if (!loader) {
                throw new Error(`No loader registered for asset type: ${record.type.name}`);
            }

            (loader.load(this, record) as Promise<T>).then((asset: T) => {
                const ref = new AssetRef(record.id, asset);

                this.loadedAssets.set(record.id.toString(), new WeakRef(ref));
                this.inFlightAssets.delete(record.id.toString());

                return ref;
            }).then(resolve).catch(reject);
        });

        this.inFlightAssets.set(record.id.toString(), promise);

        return promise;
    }

    getAssetPath(dataAsset: AssetID) {
        const assetRecord = this.knownAssets.get(dataAsset.toString());

        if (!assetRecord) {
            throw new Error(`Asset not found: ${dataAsset}`);
        }

        return this.resolveAssetPath(assetRecord);
    }

    resolveAssetPath(assetRecord: AssetRecord) {
        return `${this.rootPath}/${assetRecord.path}`;
    }

    getAssetRecord(path: string) {
        for (const assetRecord of this.knownAssets.values()) {
            if (assetRecord.path === path) {
                return assetRecord;
            }
        }

        return null;
    }

    getAssetRecordById(id: AssetID): AssetRecord | null {
        const record = this.knownAssets.get(id.toString());
        return record ? record : null;
    }

    getAssetIdByPath(path: string): AssetID | null {
        const record = this.getAssetRecord(path);
        return record ? record.id : null;
    }

    registerAsset(record: AssetRecord) {
        this.knownAssets.set(record.id.toString(), record);

        this.commit();
    }

    async commit() {
        const serialized: z.input<typeof LibraryDataSchema> = {
            assets: Array.from(this.knownAssets.values()).map(asset => ({
                id: asset.id.toString(),
                type: asset.type.name,
                path: asset.path,
                depends: asset.depends?.map(id => id.toString())
            }))
        };

        const json = JSON.stringify(serialized, null, 4);

        await fs.writeText(`${this.rootPath}/library.json`, json);
    }
}