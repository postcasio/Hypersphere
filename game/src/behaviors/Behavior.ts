import type {Actor} from "../actors/Actor";

export class Behavior<T extends Actor> {
    protected actor: T;

    constructor(actor: T) {
        this.actor = actor;
    }
    onUpdate(dt: number): void {

    }
}