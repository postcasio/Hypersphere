import {Spatial} from "./Spatial";
import {PointLightComponent} from "../components/PointLight";

export class PointLight extends Spatial {
    onCreate() {
        super.onCreate();
        this.addComponentOf(PointLightComponent);
    }

    get light(): PointLightComponent {
        return this.getComponent(PointLightComponent)!;
    }
}

