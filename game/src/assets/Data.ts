import {Asset} from "./Asset";
import type {AssetID} from "./AssetID";
import {Library} from "../library/Library";


interface DataOptions {
    id: AssetID;
    name: string;
    data: ArrayBuffer;
}
@Library.asset
export class Data extends Asset {
    data: ArrayBuffer;

    constructor(options: DataOptions) {
        super(options.id, options.name);

        this.data = options.data;
    }

    dispose() {}
}