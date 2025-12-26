import {Actor} from "./Actor";
import {EnvironmentComponent} from "../components/Environment";

export class Environment extends Actor {
    onCreate() {
        super.onCreate();

        this.addComponentOf(EnvironmentComponent);
    }
}