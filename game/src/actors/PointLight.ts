import {Spatial, assetId as spatialAssetId} from "./Spatial";
import {PointLightComponent} from "../components/PointLight";
import {AssetID, Class} from "../assets";
import {Hypergraph} from "../hypergraph/Hypergraph";

export class PointLight extends Spatial {
    onCreate() {
        super.onCreate();
        this.addComponentOf(PointLightComponent);
    }

    get light(): PointLightComponent {
        return this.getComponent(PointLightComponent)!;
    }
}

export const assetId = new AssetID('5ccb3d58-24b7-4a45-9cf6-12e74ef293c7');

Hypergraph.registerClass({
    id: assetId,
    name: 'PointLight',
    description: 'A point light actor that emits light in all directions from a single point in space.',
})(async (library) => new Class({
    id: assetId,
    name: 'PointLight',
    parent: await library.loadAsset(Class, spatialAssetId),
    script: {
        nativeClass: PointLight
    }
}));
