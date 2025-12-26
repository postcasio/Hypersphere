import {Actor} from "./Actor";
import {TransformComponent} from "../components/Transform";

export class Spatial extends Actor {
    onCreate() {
        super.onCreate();

        this.addComponentOf(TransformComponent);
    }
}