// filepath: /Users/dominic/CLionProjects/Hypersphere/game/src/behaviors/OrbitAroundPoint.ts
import {Behavior} from "./Behavior";
import type {Actor} from "../actors/Actor";
import {TransformComponent} from "../components/Transform";

// Behavior that orbits an actor around a point in the XZ plane.
// origin and radius are optional. Height and speed are optional helpers.
export class OrbitAroundPointBehavior extends Behavior<Actor> {
    origin: Vec3;
    radius: number;
    height: number;
    speed: number;

    constructor(actor: Actor, origin: Vec3 = new Vec3(0, 0, 0), radius: number = 5.0, height: number = 5.0, speed: number = 1.0) {
        super(actor);
        this.origin = origin;
        this.radius = radius;
        this.height = height;
        this.speed = speed;
    }

    onUpdate(dt: number): void {
        const tf = this.actor.getComponent(TransformComponent);
        if (!tf) {
            return;
        }

        // Use the same absolute-time based orbit as the original code but allow scaling via `speed`.
        const t = Date.now() * 0.0001 * this.speed;
        const x = Math.cos(t) * this.radius + this.origin.x;
        const z = Math.sin(t) * this.radius + this.origin.z;

        tf.position.set(x, this.height + this.origin.y, z);
        tf.lookAt(this.origin, Vec3.UP);
    }
}

