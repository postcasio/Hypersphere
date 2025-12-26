import type {DragDropPayload} from "./DragDropPayload";
import {type Asset, AssetID} from "../../assets";
import type {ConstructorType} from "../../types";
import {Library} from "../../library/Library";

interface Payload {
    type: string;
    id: string;
}

export class AssetDragDropPayload implements DragDropPayload {
    type = 'Asset' as const;
    data: {
        type: ConstructorType<Asset>;
        id: AssetID;
    };

    constructor(type: ConstructorType<Asset>, id: AssetID) {
        this.data = {
            type: type,
            id: id
        };
    }

    serialize(): string {
        return JSON.stringify({
            type: this.data.type.name,
            id: this.data.id.toString()
        });
    }

    static deserialize(payload: UIDropPayload): AssetDragDropPayload {
        const data: Payload = JSON.parse(payload.data);
        const assetClass = Library.getAssetClassByName(data.type)!;

        return new AssetDragDropPayload(assetClass, new AssetID(data.id));
    }
}