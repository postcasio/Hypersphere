import {Actor, assetId as actorAssetId} from "./Actor";
import {EnvironmentComponent} from "../components/Environment";
import {AssetID, Class} from "../assets";
import {Hypergraph} from "../hypergraph/Hypergraph";

export class Environment extends Actor {
    onCreate() {
        super.onCreate();

        this.addComponentOf(EnvironmentComponent);
    }
}

export const assetId = new AssetID('6279b371-473a-4a99-92fb-bd03a273462d');

Hypergraph.registerClass({
    id: assetId,
    name: 'Environment',
    description: 'An environment actor that manages global settings like lighting and skybox.',
})(async (library) => new Class({
    id: assetId,
    name: 'Environment',
    parent: await library.loadAsset(Class, actorAssetId),
    script: {
        nativeClass: Environment
    }
}));