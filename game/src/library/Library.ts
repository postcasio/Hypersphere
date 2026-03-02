import {Asset, AssetID, AssetRef, Class} from "../assets";
import type {ConstructorType} from "../types";
import {z} from "zod";
import type {Loader} from "../assets/loaders/Loader";
import {Registry} from "../Registry";
import {path as pathUtils} from "../utils";
import {Hypergraph} from "../hypergraph/Hypergraph";


const AssetRecordSchema = z.object({
    id: z.string().transform((val) => new AssetID(val)),
    name: z.string().optional().transform((val) => val ?? ''),
    type: z.string().transform((val) => Library.assetClassRegistry.getById(new AssetID(val))!),
    path: z.string(),
    depends: z.array(z.string().transform((val) => new AssetID(val))).default([]),
});

export type ScriptAssetRecord = z.output<typeof AssetRecordSchema>;

export type AssetRecord = ScriptAssetRecord;

const LibraryDataSchema = z.object({
    assets: z.array(AssetRecordSchema)
});

export type LibraryData = z.infer<typeof LibraryDataSchema>;

export interface AssetLibraryInfo {
    loader?: Loader<Asset>;
    icon?: string;
}

export class Library {
    rootPath: string;

    static nativeAssets: Map<string, AssetRecord> = new Map();
    knownAssets: Map<string, AssetRecord> = new Map();
    loadedAssets: Map<string, WeakRef<AssetRef>> = new Map();
    inFlightAssets: Map<string, Promise<AssetRef>> = new Map();

    static assetClassRegistry: Registry<ConstructorType<Asset>, AssetLibraryInfo> = new Registry();

    watcher?: FileWatcher;

    constructor(rootPath: string) {
        this.rootPath = rootPath;

        console.log(`Library initialized with root path: ${this.rootPath}`);
    }

    static importNativeAssets() {
        for (const registration of Hypergraph.classRegistry.getRegistrations()) {
            Library.nativeAssets.set(registration.info.id.toString(), {
                id: registration.info.id,
                type: Class,
                path: '',
                name: registration.info.name || registration.info.id.toString(),
                depends: []
            });
        }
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
        for (const a of data.assets) {
            // Cast id to AssetID — schema validated it's a string
            this.knownAssets.set(a.id.toString(), {
                id: a.id,
                type: a.type,
                path: a.path,
                name: a.name || pathUtils.basename(a.path),
                depends: a.depends.slice(),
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
        let id: AssetID;

        if (typeof typeOrRecord === 'function' && (typeOrRecord as any).prototype instanceof Asset) {
            if (!assetId) {
                throw new Error('Asset ID is required when calling loadAsset with an asset class.');
            }

            id = assetId;
        } else {
            id = (typeOrRecord as AssetRecord).id;
        }


        if (!id || id.equals(AssetID.Null)) {
            throw new Error(`Asset not found: ${id}`);
        }

        if (this.inFlightAssets.has(id.toString())) {
            return this.inFlightAssets.get(id.toString())! as Promise<AssetRef<T>>;
        }

        if (this.loadedAssets.has(id.toString())) {
            const weakRef = this.loadedAssets.get(id.toString())!;
            const assetRef = weakRef.deref();

            if (assetRef) {
                return Promise.resolve(assetRef as AssetRef<T>);
            }
        }

        const classFactory = Hypergraph.classRegistry.getById(id);

        if (classFactory) {
            return classFactory(this).then((classAsset) => {
                const ref: AssetRef<T> = new AssetRef(classAsset.id, classAsset as unknown as T);

                this.loadedAssets.set(classAsset.id.toString(), new WeakRef(ref));
                return ref;
            });
        }

        const record = this.knownAssets.get(id.toString());

        if (!record) {
            throw new Error(`Asset not found: ${id}`);
        }

        const promise = new Promise<AssetRef<T>>((resolve, reject) => {
            const reg = Library.assetClassRegistry.getRegistrationByItem(record.type)!;

            const loader = reg.info.loader as Loader<T> | undefined;

            if (!loader) {
                throw new Error(`No loader registered for asset type: ${record.type.name}`);
            }

            loader.load(this, record).then((asset: T) => {
                const ref = new AssetRef(record.id, asset);

                this.loadedAssets.set(record.id.toString(), new WeakRef(ref));
                this.inFlightAssets.delete(record.id.toString());

                console.log(`Loaded asset: ${record.name} (${record.id.toString()})`, asset);

                return ref;
            }).then(resolve).catch(() => {
                this.inFlightAssets.delete(record.id.toString());
                reject();
            });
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
        return `${this.rootPath}/${(assetRecord as ScriptAssetRecord).path}`;
    }

    getAssetRecordByPath(path: string) {
        for (const assetRecord of this.knownAssets.values()) {
            if ((assetRecord as ScriptAssetRecord).path === path) {
                return assetRecord;
            }
        }

        return null;
    }

    getAssetRecordById(id: AssetID): AssetRecord | null {
        const native = Library.nativeAssets.get(id.toString());
        if (native) {
            return native;
        }
        const record = this.knownAssets.get(id.toString());
        return record ? record : null;
    }

    getAssetIdByPath(path: string): AssetID | null {
        const record = this.getAssetRecordByPath(path);
        return record ? record.id : null;
    }

    persistAsset(record: AssetRecord) {
        console.log(`Persisting asset: ${record.id.toString()} (${JSON.stringify(record)})`);
        console.log(record.type.name);
        this.knownAssets.set(record.id.toString(), record);

        this.commit();
    }

    registerAsset(record: AssetRecord) {
        this.knownAssets.set(record.id.toString(), record);
    }

    async commit() {
        const serialized: z.input<typeof LibraryDataSchema> = {
            assets: this.getAssetRecords()
                .map((asset) => {
                    const typeId = Library.assetClassRegistry.getId(asset.type);
                    console.log(`Type ID for asset ${asset.id.toString()}: ${typeId?.toString()}`);

                    return {
                        id: asset.id.toString(),
                        type: typeId!.toString(),
                        path: asset.path,
                        name: asset.name,
                        depends: asset.depends.map(id => id.toString())
                    }
                })
        };

        const json = JSON.stringify(serialized, null, 4);

        await fs.writeText(`${this.rootPath}/library.json`, json);
    }

    getAssetRecords() {
        return Array.from(this.knownAssets.values()).concat(Array.from(Library.nativeAssets.values()));
    }

    static getAssetIcon(type: ConstructorType<Asset>): string | undefined {
        const reg = Library.assetClassRegistry.getRegistrationByItem(type);
        return reg?.info.icon;
    }
}