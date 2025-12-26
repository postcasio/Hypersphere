import {Spatial} from "./Spatial";
import {CameraComponent} from "../components/Camera";

export class Camera extends Spatial {
    onCreate() {
        super.onCreate();

        this.addComponentOf(CameraComponent);
    }
}