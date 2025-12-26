import type {Asset} from "./Asset";
import type {AssetRecord} from "../library/Library";
import type {AssetID} from "./AssetID";

export class AssetRef<T extends Asset = Asset> {
    asset?: T;
    id: AssetID;
    ready: boolean;

    constructor(id: AssetID, asset?: T) {
        this.asset = asset;
        this.ready = !!asset;
        this.id = id;
    }

    updateAsset(asset: T) {
        this.asset = asset;
        this.ready = true;
    }
}