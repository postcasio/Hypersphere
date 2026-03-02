import {StaticMeshComponent} from "../components/StaticMesh";
import {assetId as spatialAssetId, Spatial} from "./Spatial";
import {AssetID, Class} from "../assets";
import {Hypergraph} from "../hypergraph/Hypergraph";

export class StaticMesh extends Spatial {
    onCreate() {
        super.onCreate();

        this.addComponentOf(StaticMeshComponent);
    }
}

export const assetId = new AssetID('aac99579-d6f1-47b0-a5c3-f3ba4d200685');
Hypergraph.registerClass({
    id: assetId,
    name: 'StaticMesh',
    description: 'A static mesh actor that represents a non-animated 3D model in the scene.',
})(async (library) => new Class({
    id: assetId,
    name: 'StaticMesh',
    parent: await library.loadAsset(Class, spatialAssetId),
    script: {
        nativeClass: StaticMesh
    }
}));
