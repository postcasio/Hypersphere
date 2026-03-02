import type {World} from "../world/World";
import type {ComponentCtor} from "../world/types";
import {Component} from "../components/Component";
import {EDITOR_PROPERTIES_FOR, type EditorProperties, int} from "../editor/editor-properties";
import {NameComponent} from "../components/Name";
import {AssetID, Class} from "../assets";
import {number, string} from "../hypergraph/types";
import {Hypergraph} from "../hypergraph/Hypergraph";
import {objectAssetId} from "../hypergraph/nativeClassIds";

export class Actor {
    world: World;
    id: number;

    constructor(world: World, id: number) {
        this.world = world;
        this.id = id;
    }

    getName() {
        const nameComponent = this.getComponent(NameComponent);
        return nameComponent?.name ?? `Entity ${this.id}`;
    }

    static [EDITOR_PROPERTIES_FOR('Actor')](obj: Actor): EditorProperties<Actor> {
        return {
            name: 'Actor',
            createFieldWidget(obj: Actor, list: UIPropertyList): UIWidget {
                return new UIText({
                    text: obj.constructor.name
                });
            },
            properties: [
                {name: 'Entity ID', key: 'id', type: int({readOnly: true})}
            ]
        };
    }

    onCreate(): void {
        // Called when the actor is created
    }

    onDestroy(): void {
        // Called when the actor is destroyed
    }

    onUpdate(delta: number): void {
        // Called every frame with the time since the last update
    }

    addComponentOf<T extends Component>(Ctor: ComponentCtor<T>, ...args: ConstructorParameters<ComponentCtor<T>>): T {
        return this.world.addComponentOf(this.id, Ctor, ...args);
    }

    addComponent<T extends Component>(component: T): T {
        return this.world.addComponent(this.id, component);
    }

    getComponent<T extends Component>(Ctor: ComponentCtor<T>): T | undefined {
        return this.world.getComponent(this.id, Ctor);
    }

    hasComponent<T extends Component>(Ctor: ComponentCtor<T>): boolean {
        return this.world.hasComponent(this.id, Ctor);
    }

    removeComponent<T extends Component>(Ctor: ComponentCtor<T>): boolean {
        return this.world.removeComponent(this.id, Ctor);
    }
}

export const assetId = new AssetID('6d05d9dd-384d-4d8a-9ff6-7800651651a9');

Hypergraph.registerClass({
    id: assetId,
    name: 'Actor',
    description: 'Base class for all actors in the world.'
})(async (library) => new Class({
    id: assetId,
    name: 'Actor',
    parent: await library.loadAsset(Class, objectAssetId),
    script: {
        nativeClass: Actor
    },
    methods: [
        { name: 'getName', arguments: [], returnType: string() },
    ],
    properties: [
        { name: 'id', type: number(), initialValue: undefined }
    ]
}));