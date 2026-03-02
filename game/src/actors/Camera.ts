import {Spatial, assetId as spatialAssetId} from "./Spatial";
import {CameraComponent} from "../components/Camera";
import {AssetID, Class} from "../assets";
import {Hypergraph} from "../hypergraph/Hypergraph";

export class Camera extends Spatial {
    onCreate() {
        super.onCreate();

        this.addComponentOf(CameraComponent);
    }
}

export const assetId = new AssetID('a5435e31-b864-4e27-92be-988196cce684');

Hypergraph.registerClass({
    id: assetId,
    name: 'Camera',
    description: 'A camera actor that can be placed in the scene to provide a viewpoint.',
})(async (library) => new Class({
    id: assetId,
    name: 'Camera',
    parent: await library.loadAsset(Class, spatialAssetId),
    script: {
        nativeClass: Camera
    }
}));