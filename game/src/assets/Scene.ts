import {Asset} from "./Asset";
import type {AssetID} from "./AssetID";

export interface SceneOptions {
    name: string;
    id: AssetID;
}
export class Scene extends Asset {
    dispose(): void {

    }

    constructor(options: SceneOptions) {
        super(options.id, options.name);

        this.name = options.name;
        this.id = options.id;
    }

}