import {AssetID} from "./AssetID";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    instanceOf,
    string
} from "../editor/editor-properties";
import {AssetRef} from "./AssetRef";

export enum AssetType {
    Unknown,
    Texture,
    StaticMesh,
    Material,
    MaterialInstance,
    Scene,
    Data
}

export abstract class Asset {
    id: AssetID;
    name: string;

    constructor(id: AssetID, name: string) {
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

    abstract dispose(): void;

    abstract clone(): Asset;

    createRef(): AssetRef<typeof this> {
        return new AssetRef<typeof this>(this.id, this);
    }
}