import {Class} from "./Class";
import {Hypergraph} from "../hypergraph/Hypergraph";
// import {objectAssetId} from "../hypergraph/nativeClassIds";



export class AssetID {
    value: string;

    constructor(value?: string) {
        this.value = value ?? crypto.randomUUID();
    }

    equals(other: AssetID): boolean {
        return this.value === other.value;
    }

    toString(): string {
        return this.value;
    }

    isNull(): boolean {
        return this.equals(AssetID.Null);
    }

    static Null = new AssetID("00000000-0000-0000-0000-000000000000");
}

const objectAssetId = new AssetID('830abdec-5dc9-48a2-bd44-43de6ed7b125');

export const assetId = new AssetID('d05d2151-8432-436b-a125-1ad96b5c9810');

Hypergraph.registerClass({
    id: assetId,
    name: 'AssetID',
    description: 'Unique identifier for an asset.'
})(async (library) => new Class({
    id: assetId,
    name: 'AssetID',
    parent: await library.loadAsset(Class, objectAssetId),
    script: {
        nativeClass: AssetID
    }
}));