import {Actor, assetId as actorAssetId} from "./Actor";
import {DirectionalLightComponent} from "../components/DirectionalLight";
import {AssetID, Class} from "../assets";
import {Hypergraph} from "../hypergraph/Hypergraph";

export class DirectionalLight extends Actor {
    onCreate() {
        super.onCreate();
        this.addComponentOf(DirectionalLightComponent);
    }

    get light(): DirectionalLightComponent {
        return this.getComponent(DirectionalLightComponent)!;
    }
}

export const assetId = new AssetID('18126fd9-4a97-4ef8-b2b1-a9f9537851cd');

Hypergraph.registerClass({
    id: assetId,
    name: 'DirectionalLight',
    description: 'A directional light actor that simulates sunlight by casting parallel light rays.',
})(async (library) => new Class({
    id: assetId,
    name: 'DirectionalLight',
    parent: await library.loadAsset(Class, actorAssetId),
    script: {
        nativeClass: DirectionalLight
    }
}));