import {Actor, assetId as actorAssetId} from "./Actor";
import {TransformComponent} from "../components/Transform";
import {AssetID, Class} from "../assets";
import {Hypergraph} from "../hypergraph/Hypergraph";

export class Spatial extends Actor {
    onCreate() {
        super.onCreate();

        this.addComponentOf(TransformComponent);
    }
}

export const assetId = new AssetID('fcfa9765-51e2-4b06-ae22-73e12d88ef41');

Hypergraph.registerClass({
    id: assetId,
    name: 'Spatial',
    description: 'An actor that has a position in 3D space.',
})(async (library) => new Class({
    id: assetId,
    name: 'Spatial',
    parent: await library.loadAsset(Class, actorAssetId),
    script: {
        nativeClass: Spatial
    }
}));