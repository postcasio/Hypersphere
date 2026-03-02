import {Registry, type RegistryRegistration, type RegistryRegistrationOptions} from "../Registry";
import type {ConstructorType} from "../types";
import type {Subeditor} from "./subeditors/Subeditor";
import {Asset, AssetID} from "../assets";

export interface AssetEditorInfo {
    assetClass: ConstructorType<Asset>;
    load: (id: AssetID) => Promise<Subeditor<Asset>>;
    create: () => Promise<Subeditor<Asset>>;
}
export class AssetEditorRegistry extends Registry<ConstructorType<Subeditor<Asset>>, AssetEditorInfo> {
    private byAssetClass: Map<ConstructorType<Asset>, RegistryRegistration<ConstructorType<Subeditor<Asset>>, AssetEditorInfo>> = new Map();

    addRegistration(item: ConstructorType<Subeditor<Asset>>, registration: RegistryRegistrationOptions<ConstructorType<Subeditor<Asset>>, AssetEditorInfo>) {
        super.addRegistration(item, registration);

        this.byAssetClass.set(registration.assetClass, { item, info: registration });
    }

    getRegistrationByAssetClass(assetClass: ConstructorType<Asset>): RegistryRegistration<ConstructorType<Subeditor<Asset>>, AssetEditorInfo> | undefined {
        return this.byAssetClass.get(assetClass);
    }

    getByAssetClass(assetClass: ConstructorType<Asset>): ConstructorType<Subeditor<Asset>> | undefined {
        return this.getRegistrationByAssetClass(assetClass)?.item;
    }

}