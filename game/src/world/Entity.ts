import type {Entity} from "./types";
import type {World} from "./World";
import {ActorComponent} from "../components/Actor";

export function getEntityName(world: World, entity: Entity) {
    const ac = world.getComponent(entity, ActorComponent);

    return ac?.actor?.getName() || `Entity ${entity}`;
}