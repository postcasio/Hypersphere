import type {Asset} from "../Asset";
import {type AssetRecord, Library} from "../../library/Library";

export interface Loader<T extends Asset> {
    /**
     * Load an asset from the given path.
     * @param assetRecord The AssetRecord from the Library.
     * @returns A promise that resolves to the loaded asset.
     */
    load(library: Library, assetRecord: AssetRecord): Promise<T>;
}