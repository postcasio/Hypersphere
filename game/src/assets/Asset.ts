import {AssetID} from "./AssetID";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    instanceOf,
    string
} from "../editor/editor-properties";
import {AssetRef} from "./AssetRef";
import {Class} from "./Class";
import {Hypergraph} from "../hypergraph/Hypergraph";
import {objectAssetId} from "../hypergraph/nativeClassIds";

export class Asset {
    id: AssetID;
    name: string;

    constructor(id: AssetID, name: string) {
        if (this.constructor === Asset) {
            throw new Error("Cannot instantiate abstract class Asset directly.");
        }

        this.id = id;
        this.name = name;
    }

    static [EDITOR_PROPERTIES_FOR('Asset')](obj: Asset): EditorProperties<Asset> {
        return {
            name: 'Asset',
            properties: [
                { key: 'id', name: 'ID', type: instanceOf(AssetID) },
                { key: 'name', name: 'Name', type: string({ readOnly: true }) }
            ]
        };
    }

    dispose(): void {
        // Override in subclasses to clean up resources
    }

    clone(): Asset {
        return new Asset(this.id, this.name);
    }

    createRef(): AssetRef<typeof this> {
        return new AssetRef<typeof this>(this.id, this);
    }
}

export const assetId = new AssetID('11cad80f-2efc-475e-8048-50143f2da3b8');
Hypergraph.registerClass({
    id: assetId,
    name: 'Asset',
    description: 'Base class for all assets.'
})(async (library) => new Class({
    id: assetId,
    name: 'Asset',
    parent: await library.loadAsset(Class, objectAssetId),
    script: {
        nativeClass: Asset
    }
}));