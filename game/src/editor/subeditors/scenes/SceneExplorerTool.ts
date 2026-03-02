import type {SceneEditor} from "./SceneEditor";
import {SubeditorTool, type SubeditorToolOptions} from "../SubeditorTool";
import type {Entity} from "../../../world/types";
import {ActorComponent} from "../../../components/Actor";
import {NameComponent} from "../../../components/Name";
import type {Scene} from "../../../assets";
import {UIClassField} from "../../ui/UIClassField";
import {AssetID, Class} from "../../../assets";
import {game} from "../../../main";
import {assetId as actorAssetId} from "../../../actors/Actor";
import type {ConstructorType} from "../../../types";
import type {Actor} from "../../../actors";

export interface SceneExplorerToolOptions extends SubeditorToolOptions<SceneEditor> {
    onSelectEntity?: (entity: Entity) => void;
    onSelectScene?: (scene?: Scene) => void;
}

export class SceneExplorerTool extends SubeditorTool<SceneEditor> {
    propertyList: UIPropertyList;
    onSelectEntity?: (entity: Entity) => void;
    onSelectScene?: (scene: Scene) => void;

    private selectedActorClassId: AssetID = AssetID.Null;

    constructor(options: SceneExplorerToolOptions) {
        super(options);

        this.onSelectEntity = options.onSelectEntity;
        this.onSelectScene = options.onSelectScene;

        this.propertyList = new UIPropertyList({
            heading: 'Scene',
            expanded: true,
            id: new UIID(`${this.id}.ScenePropertyList`)
        });

        // Add a refresh button so we only update the list when requested
        const refreshButton = new UIButton({
            id: `${this.id}.refresh`,
            label: 'Refresh',
            onClick: () => this.updateChildren()
        });

        const actorClassField = new UIClassField({
            id: `${this.id}.ActorClass`,
            rootClassId: actorAssetId,
            width: 220,
            value: () => this.selectedActorClassId,
            onChange: (newValue) => {
                this.selectedActorClassId = newValue;
            }
        });

        const addActorButton = new UIButton({
            id: `${this.id}.addActor`,
            label: 'Add',
            onClick: async () => {
                const classId = this.selectedActorClassId;
                if (!classId || classId.equals(AssetID.Null)) {
                    console.warn('SceneExplorerTool: No actor class selected');
                    return;
                }

                const classAssetRef = await game.library.loadAsset(Class, classId);
                const classAsset = classAssetRef.asset;
                if (!classAsset) {
                    console.warn(`SceneExplorerTool: Failed to load Class asset ${classId.toString()}`);
                    return;
                }

                // Only native classes can be instantiated directly right now.
                const script = classAsset.classInfo as any;
                const nativeCtor = script?.nativeClass as ConstructorType<Actor> | undefined;
                if (!nativeCtor) {
                    console.warn(`SceneExplorerTool: Selected class '${classAsset.name}' has no nativeClass; cannot instantiate`);
                    return;
                }

                const actor = this.subeditor.world.createActor(nativeCtor, classAsset.name);

                // Refresh list + select the spawned entity.
                this.updateChildren();
                this.onSelectEntity?.(actor.id as Entity);
            }
        });

        const toolbar = new UIToolbar();
        toolbar.children.push(actorClassField);
        toolbar.children.push(addActorButton);
        toolbar.children.push(refreshButton);

        // Put the refresh button before the property list
        this.window.children.push(toolbar);

        const section = new UIScrollableContainer();
        section.children.push(this.propertyList);
        this.window.children.push(section);

        // Populate initial list once (don't update every render)
        this.updateChildren();
    }

    updateChildren() {
        const world = this.subeditor.world;

        this.propertyList.children = [];

        for (const entity of world.queryAll()) {
            const actorClass = world.getComponent(entity, ActorComponent)?.actor?.constructor.name ?? 'Unknown Actor';
            const name = world.getComponent(entity, NameComponent) ?.name ?? `${entity}`;

            const entityItem = new UIPropertyItem({
                id: new UIID(`Entity.${entity}`),
                label: `${name}`,
                selectable: true,
                selected: () => entity === this.subeditor.selectedObject,
                onSelect: (selected) => {
                    if (selected) {
                        console.log(`Selected entity ${entity} (${name})`);
                        this.onSelectEntity?.(entity);
                    }
                    else {
                        console.log(`Deselected entity ${entity} (${name})`);
                        this.onSelectEntity?.(0);
                    }
                }
            });

            entityItem.children.push(new UIText({text: `${actorClass}`}));

            this.propertyList.children.push(entityItem);
        }
    }

    onRender(): void {
        // We no longer update on every render. The list is refreshed by the Refresh button.
        super.onRender();
    }
}
