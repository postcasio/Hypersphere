import {Asset} from "./Asset";
import type {Material} from "./Material";
import type {AssetID} from "./AssetID";

export interface MaterialInstanceOptions {
    id: AssetID;
    name?: string;
    material: Material;
}
export class MaterialInstance extends Asset {
    material: Material;

    constructor(options: MaterialInstanceOptions) {
        super(options.id, options.name ?? `${options.material.name}.instance`);

        this.material = options.material;
    }
}