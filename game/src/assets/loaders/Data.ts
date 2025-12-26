import type {Loader} from "./Loader";
import {Data} from '../Data';
import {path} from "../../utils";
import {type AssetRecord, Library} from "../../library/Library";


@Library.loader(Data)
export class DataLoader implements Loader<Data> {
    async load(library: Library, assetRecord: AssetRecord): Promise<Data> {
        const assetPath = library.resolveAssetPath(assetRecord);
        const data = await fs.readBinary(assetPath);

        return new Data({
            id: assetRecord.id,
            name: path.filename(assetPath),
            data: data,
        });
    }
}