import {Actor} from "./Actor";
import {DirectionalLightComponent} from "../components/DirectionalLight";

export class DirectionalLight extends Actor {
    onCreate() {
        super.onCreate();
        this.addComponentOf(DirectionalLightComponent);
    }

    get light(): DirectionalLightComponent {
        return this.getComponent(DirectionalLightComponent)!;
    }
}

