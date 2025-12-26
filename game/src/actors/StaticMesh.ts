import {StaticMeshComponent} from "../components/StaticMesh";
import {Spatial} from "./Spatial";

export class StaticMesh extends Spatial {
    onCreate() {
        super.onCreate();

        this.addComponentOf(StaticMeshComponent);
    }
}