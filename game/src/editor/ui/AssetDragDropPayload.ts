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
        const typeId = Library.assetClassRegistry.getId(this.data.type);

        return JSON.stringify({
            type: typeId?.toString(),
            id: this.data.id.toString()
        });
    }

    static deserialize(payload: UIDropPayload): AssetDragDropPayload {
        const data: Payload = JSON.parse(payload.data);
        console.log(`Deserializing AssetDragDropPayload`, data);
        const assetClass = Library.assetClassRegistry.getById(new AssetID(data.type))!;
        console.log(`Deserialized AssetDragDropPayload: type=${data.type}, id=${data.id}`, assetClass);

        return new AssetDragDropPayload(assetClass, new AssetID(data.id));
    }
}