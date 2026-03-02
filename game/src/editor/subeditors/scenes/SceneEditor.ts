import {Subeditor} from "../Subeditor";
import {Scene} from "../../../assets/Scene";
import {World} from "../../../world/World";
import type {Entity} from "../../../world/types";
import {ViewportTool} from "../tools/ViewportTool";
import {SceneExplorerTool} from "./SceneExplorerTool";
import {AssetID} from "../../../assets/AssetID";
import {InspectorTool} from "../tools/InspectorTool";
import {ActorComponent} from "../../../components/Actor";
import {buildPropertyListFromObject, hasEditorSupport} from "../../editor-properties";
import {getEntityName} from "../../../world/Entity";
import {Editor} from "../../Editor";
import {MaterialLibrary} from "../../../assets";
import {materialLibraryEditorCreator, materialLibraryEditorLoader} from "../material-libraries/MaterialLibraryEditor";

export interface SceneEditorOptions {
    asset: Scene;
}

@Editor.assetEditorRegistry.register({
    id: new AssetID('b5c2cded-3b68-46bd-a1a8-a73d33c00cea'),
    name: 'Scene Editor',
    description: 'Editor for 3D scenes.',
    assetClass: Scene,
    create: sceneEditorCreator,
    load: sceneEditorLoader
})
export class SceneEditor extends Subeditor<Scene> {
    world: World = new World();

    viewportTools: ViewportTool<SceneEditor>[] = [];
    inspectorTool: InspectorTool<Scene>;
    selectedObject: Entity | Scene = 0;

    toolbar: UIToolbar;

    constructor(options: SceneEditorOptions) {
        super({...options, title: `Scene Editor - ${options.asset.name}`});

        this.inspectorTool = new InspectorTool<Scene>({
            title: 'Inspector',
            instance: 0,
            subeditor: this,
            heading: 'Scene Properties'
        });

        this.viewportTools.push(new ViewportTool({
            title: 'Viewport',
            instance: 0,
            subeditor: this,
            world: this.world
        }));

        this.tools = [...this.viewportTools, this.inspectorTool];

        this.tools.push(new SceneExplorerTool({
            title: 'Explorer',
            instance: 0,
            subeditor: this,
            onSelectEntity: (entity: Entity) => {
                if (entity) {
                    const ac = this.world.getComponent(entity, ActorComponent)?.actor;
                    this.inspectorTool.setCustom(this.createEntityPropertyList(entity), ac?.getName?.() ?? `Entity: ${entity}`);
                } else {
                    this.inspectorTool.clear();
                }
                this.selectedObject = entity;
            },
            onSelectScene: (scene?: Scene) => {
                if (scene) {
                    this.inspectorTool.setTarget(scene, `Scene: ${scene.name}`);
                    this.selectedObject = scene || 0;
                } else {
                    this.inspectorTool.clear();
                }
                this.selectedObject = scene || 0;
            }
        }));

        this.toolbar = new UIToolbar({
            children: [
                new UIButton({
                    id: 'Play',
                    label: UIIcon.PlayArrow
                })
            ]
        });

        this.rootWindow.children.push(this.toolbar);
    }

    onRender() {

        super.onRender();
    }

    async initialize() {
        for (const tool of this.viewportTools) {
            await tool.initialize();
        }

        console.log('Scene Editor initialized');
    }

    getWindow() {
        return this.rootWindow;
    }

    onSwapChainInvalidated() {

    }

    onUpdate(deltaTime: number): void {
        this.world.update(deltaTime);
    }

    createEntityPropertyList(entity: Entity) {
        const list = new UIPropertyList({
            id: new UIID(`Entity.${entity}.PropertyList`),
            heading: getEntityName(this.world, entity),
            expanded: true
        });

        for (const component of this.world.getComponents(entity)) {
            if (hasEditorSupport(component)) {
                const built = buildPropertyListFromObject(
                    {
                        object: component,
                        id: `Entity.${entity}.Components[${component.constructor.name}]`,
                        heading: component.constructor.name.replace(/Component$/, '')
                    }
                );

                list.children.push(built);
            }
        }

        return list;
    }
}

export async function sceneEditorLoader(id: AssetID): Promise<SceneEditor> {
    const editor = new SceneEditor({
        asset: new Scene({name: 'asa', id })
    });

    await editor.initialize();

    return editor;
}

export async function sceneEditorCreator(): Promise<SceneEditor> {
    const editor = new SceneEditor({
        asset: new Scene({name: 'NewScene', id: AssetID.Null})
    });

    await editor.initialize();

    return editor;
}