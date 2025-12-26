import {Component} from "../components/Component";
import type {ActorCtor, ComponentCtor, Entity} from "./types";
import {CameraComponent} from "../components/Camera";
import type {Actor} from "../actors/Actor";
import {ActorComponent} from "../components/Actor";
import {BehaviorComponent} from "../components/Behavior";
import {NameComponent} from "../components/Name";

export class World {
    // --- Entity state ---
    private nextEntityId: number = 1;
    private alive = new Set<Entity>();

    // --- Component storage: per-type map of entity -> component instance ---
    private stores = new Map<ComponentCtor, Map<Entity, Component>>();

    // Entities ---------------------------------------------------------------
    createEntity(): Entity {
        const id = this.nextEntityId++ as Entity;
        this.alive.add(id);
        return id;
    }

    isAlive(e: Entity): boolean {
        return this.alive.has(e);
    }

    destroyEntity(e: Entity): boolean {
        this.disposeEntity(e);
        if (!this.alive.delete(e)) return false;
        // Remove all components attached to this entity
        for (const store of this.stores.values()) {
            store.delete(e);
        }
        return true;
    }

    // Actors ----------------------------------------------------------------
    createActor<T extends Actor>(Ctor: ActorCtor<T>, name?: string): T {
        const entity = this.createEntity();
        const ac: ActorComponent<T> = this.addComponent(entity, new ActorComponent());

        ac.actor = new Ctor(this, entity);

        if (name) {
            this.addComponent(entity, new NameComponent(name));
        }

        ac.actor.onCreate();

        return ac.actor;
    }

    getActor<T extends Actor>(e: Entity, Ctor: ActorCtor<T>): T | undefined {
        const ac = this.getComponent(e, ActorComponent);
        if (ac && ac.actor instanceof Ctor) {
            return ac.actor as T;
        }

        return undefined;
    }

    destroyActor(e: Entity): boolean {
        const ac = this.getComponent(e, ActorComponent);
        if (ac) {
            ac.actor?.onDestroy();
            return this.destroyEntity(e);
        }
        return false;
    }

    // Components -------------------------------------------------------------
    addComponent<T extends Component>(e: Entity, component: T): T {
        this.ensureAlive(e);
        const key = component.constructor as ComponentCtor<T>;
        let store = this.stores.get(key);
        if (!store) {
            store = new Map<Entity, Component>();
            this.stores.set(key, store);
        }
        store.set(e, component);
        return component;
    }

    addComponentOf<T extends Component>(e: Entity, Ctor: ComponentCtor<T>, ...args: ConstructorParameters<ComponentCtor<T>>): T {
        return this.addComponent(e, new Ctor(...args));
    }

    getComponent<T extends Component>(e: Entity, Ctor: ComponentCtor<T>): T | undefined {
        const store = this.stores.get(Ctor);
        return (store?.get(e) as T | undefined);
    }

    hasComponent<T extends Component>(e: Entity, Ctor: ComponentCtor<T>): boolean {
        const store = this.stores.get(Ctor);
        return !!store && store.has(e);
    }

    removeComponent<T extends Component>(e: Entity, Ctor: ComponentCtor<T>): boolean {
        const store = this.stores.get(Ctor);
        if (!store) return false;
        store.get(e)?.dispose();
        return store.delete(e);
    }

    /**
     * Return all components attached to an entity as an array.
     */
    getComponents(e: Entity): Component[] {
        this.ensureAlive(e);
        const result: Component[] = [];
        for (const store of this.stores.values()) {
            const c = store.get(e);
            if (c) result.push(c);
        }
        return result;
    }

    // Query entities that have all specified components
    queryAll(): Entity[];
    queryAll<T1 extends Component>(c1: ComponentCtor<T1>): Entity[];
    queryAll<T1 extends Component, T2 extends Component>(c1: ComponentCtor<T1>, c2: ComponentCtor<T2>): Entity[];
    queryAll<T1 extends Component, T2 extends Component, T3 extends Component>(c1: ComponentCtor<T1>, c2: ComponentCtor<T2>, c3: ComponentCtor<T3>): Entity[];
    queryAll(...ctors: ComponentCtor[]): Entity[] {
        if (ctors.length === 0) return [...this.alive];
        const result: Entity[] = [];
        outer: for (const e of this.alive) {
            for (const C of ctors) {
                const s = this.stores.get(C);
                if (!s || !s.has(e)) continue outer;
            }
            result.push(e);
        }
        return result;
    }

    update(dt: number): void {
        for (const e of this.queryAll(BehaviorComponent)) {
            const bc = this.getComponent(e, BehaviorComponent)!;
            for (const behavior of bc.behaviors) {
                behavior.onUpdate(dt);
            }
        }
    }

    // Utilities -------------------------------------------------------------
    private ensureAlive(e: Entity): void {
        if (!this.alive.has(e)) {
            throw new Error(`Entity ${e} is not alive`);
        }
    }

    getFirstCamera(): Entity {
        const cameras = this.queryAll(CameraComponent);

        if (cameras.length === 0) {
            return 0 as Entity; // No camera found, return invalid entity
        }

        return cameras[0]!;
    }

    disposeEntity(e: Entity): void {
        for (const component of this.getComponents(e)) {
            component.dispose();
        }
    }

    dispose(): void {
        for (const e of this.alive) {
            this.disposeEntity(e);
        }
        this.alive.clear();
        this.stores.clear();
    }
}