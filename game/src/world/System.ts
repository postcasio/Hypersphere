import type { World } from "./World";

export abstract class System {
  enabled = true;
  priority = 0; // lower runs earlier

  onAdded(_world: World): void {}
  onRemoved(_world: World): void {}

  abstract update(world: World, dt: number): void;
}

