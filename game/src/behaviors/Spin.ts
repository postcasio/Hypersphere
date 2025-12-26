import {Behavior} from "./Behavior";
import type {Actor} from "../actors/Actor";
import {TransformComponent} from "../components/Transform";

export class SpinBehavior extends Behavior<Actor> {
    speed: number;

    constructor(actor: Actor, speed: number = 0.5) {
        super(actor);
        this.speed = speed;
    }

    onUpdate(dt: number): void {
        const tf = this.actor.getComponent(TransformComponent);
        if (tf) {
            tf.rotateY(dt * this.speed);
            tf.rotateX(dt * this.speed * 0.5);
            tf.rotateZ(dt * this.speed * 0.25);
        }
    }
}

