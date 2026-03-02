import {Asset} from "./Asset";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";

export interface SceneOptions {
    name: string;
    id: AssetID;
}

@Library.assetClassRegistry.register({
    id: new AssetID('065dbf70-c2be-43c8-b0a5-3b3689b63812'),
    name: 'Scene',
    description: 'A 3D scene containing meshes, lights, cameras and other objects.'
})
export class Scene extends Asset {
    constructor(options: SceneOptions) {
        super(options.id, options.name);

        this.name = options.name;
        this.id = options.id;
    }

    clone(): Asset {
        return new Scene({
            id: AssetID.Null,
            name: this.name
        });
    }

    dispose(): void {

    }
}