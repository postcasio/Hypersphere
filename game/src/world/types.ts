import type { Component } from "../components/Component";
import type {Actor} from "../actors/Actor";
import type {World} from "./World";
import type {ConstructorType} from "../types";

export type Entity = number;
export type ComponentCtor<T extends Component = Component> = ConstructorType<T>;
export type ActorCtor<T extends Actor = Actor> = new (world: World, id: Entity) => T;