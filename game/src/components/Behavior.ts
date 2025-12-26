import {Component} from "./Component";
import type {Behavior} from "../behaviors/Behavior";
import type {Actor} from "../actors/Actor";

export class BehaviorComponent<T extends Behavior<Actor>> extends Component {
    behaviors: T[];

    dispose(): void {}

    constructor(...behaviors: T[]) {
        super();

        this.behaviors = behaviors;
    }
}