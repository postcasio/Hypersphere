import {Asset} from "./Asset";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import {DataLoader} from "./loaders/Data";


interface DataOptions {
    id: AssetID;
    name: string;
    data: ArrayBuffer;
}
@Library.assetClassRegistry.register({
    id: new AssetID('fd1eae95-acf7-4cba-8b62-0c7133050ebe'),
    name: 'Data',
    description: 'Generic binary data asset',
    loader: new DataLoader(),
    icon: UIIcon.Storage
})
export class Data extends Asset {
    data: ArrayBuffer;

    constructor(options: DataOptions) {
        super(options.id, options.name);

        this.data = options.data;
    }

    dispose() {}

    clone(): Asset {
        return new Data({
            id: AssetID.Null,
            name: this.name,
            data: this.data.slice(0),
        });
    }
}