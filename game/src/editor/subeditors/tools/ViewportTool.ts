import {SubeditorTool, type SubeditorToolOptions} from "../SubeditorTool";
import {SceneRenderer, type SceneRendererTarget} from "../../../render/SceneRenderer";
import {type Asset, Texture} from "../../../assets";
import type {Entity} from "../../../world/types";
import {CameraComponent} from "../../../components/Camera";
import {TransformComponent} from "../../../components/Transform";
import {ActorComponent} from "../../../components/Actor";
import {Camera} from "../../../world/Camera";
import type {Subeditor} from "../Subeditor";
import type {World} from "../../../world/World";

const mat4tmp = new Mat4(1.0);



export interface ViewportToolOptions<T extends Subeditor<Asset>> extends SubeditorToolOptions<T> {
    world?: World;
}

export class ViewportTool<T extends Subeditor<Asset>> extends SubeditorTool<T> {
    textureWidget: UITexture;
    lastExtent: UVec2 = new UVec2(0, 0);
    sceneRenderer!: SceneRenderer;
    cameraTransform: TransformComponent = new TransformComponent();
    camera: Camera = new Camera();

    // New fields to support selecting an entity camera
    cameraSelect: UISelectField;
    cameraEntityList: Entity[] = [];
    selectedCameraEntity: Entity = 0 as Entity; // 0 means "use viewport camera"
    private lastSelectedCameraEntity: Entity = 0 as Entity;

    // New fields to support selecting which render target to display
    renderTargetSelect: UISelectField;
    // Keys into SceneRenderer (string keys used to index the instance dynamically)
    renderTargetList: SceneRendererTarget[] = [];
    selectedRenderTargetIndex: number = 0;

    useSsao: boolean = true;
    useHdr: boolean = true;

    // Exposure controls the tonemapping/exposure applied in the renderer
    exposureField: UIFloatField;
    exposure: number = 1.0;

    world?: World;

    renderingEnabled: boolean = true;

    constructor(options: ViewportToolOptions<T>) {
        super({
            noPadding: true,
            title: 'Viewport',
            ...options
        });

        this.world = options.world;

        // Camera selection toolbar
        const toolbar = new UIToolbar({float: true});

        this.cameraSelect = new UISelectField({
            id: `${this.id}.CameraSelect`,
            options: ['(Viewport Camera)'],
            selectedIndex: 0,
            width: 150,
            onChangeIndex: () => {
                const idx = this.cameraSelect.selectedIndex || 0;
                // Map select index to entity id in cameraEntityList
                this.selectedCameraEntity = this.cameraEntityList[idx] ?? (0 as Entity);
            }
        });

        toolbar.children.push(this.cameraSelect);

        // Render-target selector (shows which intermediate/deferred texture to display)
        this.renderTargetSelect = new UISelectField({
            id: `${this.id}.RenderTargetSelect`,
            options: [],
            selectedIndex: 0,
            width: 200,
            onChangeIndex: () => {
                this.selectedRenderTargetIndex = this.renderTargetSelect.selectedIndex || 0;
                this.updateTexture();
            }
        });

        toolbar.children.push(this.renderTargetSelect);

        toolbar.children.push(new UICheckbox({
            id: `${this.id}.SSAOCheckbox`,
            label: 'SSAO',
            checked: true,
            onChange: (checked) => {
                this.useSsao = checked;
            }
        }));

        // Tonemap toggle: placed next to SSAO so the user can enable/disable tonemapping
        toolbar.children.push(new UICheckbox({
            id: `${this.id}.HdrCheckbox`,
            label: 'HDR',
            checked: this.useHdr,
            onChange: async (checked) => {
                this.useHdr = checked;
                this.renderingEnabled = false;

                dispatch.after(0, async () => {
                    this.updateRenderer();

                    await this.sceneRenderer.initialize({
                        extent: this.lastExtent,
                        format: checked ? ImageFormat.eR16G16B16A16Sfloat : ImageFormat.eR8G8B8A8Unorm
                    });

                    this.updateTexture();

                    this.renderingEnabled = true;
                });
            }
        }));

        // Exposure control: UIFloatField with drag enabled
        this.exposureField = new UIFloatField({
            id: `${this.id}.Exposure`,
            value: () => this.exposure,
            min: 0.0,
            max: 10.0,
            step: 0.01,
            drag: true,
            width: 140,
            onChange: (v) => {
                this.exposure = v;
            }
        });

        toolbar.children.push(this.exposureField);

        this.textureWidget = new UITexture({
            extent: new UVec2(256, 256),
        });


        this.window.children.push(this.textureWidget);
        this.window.children.push(toolbar);

        this.updateRenderer();
    }

    updateRenderer() {
        if (this.sceneRenderer) {
            this.sceneRenderer.dispose();
        }

        this.sceneRenderer = new SceneRenderer();

        // The set of render targets is static (doesn't change at runtime), so build
        // the key list and dropdown options once here rather than every frame.
        const candidateKeys: SceneRendererTarget[] = [
            'finalOutputTexture',
            'taaOutputTexture',
            'bloomOutputTexture',
            'lightingOutputTexture',
            'ssaoTexture',
            'ssaoBlurTexture',
            'albedoTexture',
            'positionTexture',
            'normalTexture',
            'ormTexture',
            'depthTexture',
            'motionVectorsTexture'
        ];

        const displayNames: { [key: string]: string } = {
            finalOutputTexture: 'Final Output',
            taaOutputTexture: 'TAA Output',
            bloomOutputTexture: 'Bloom Output',
            lightingOutputTexture: 'Lighting',
            ssaoTexture: 'SSAO',
            ssaoBlurTexture: 'SSAO (Blurred)',
            albedoTexture: 'Albedo',
            positionTexture: 'Position',
            normalTexture: 'Normal',
            ormTexture: 'ORM',
            depthTexture: 'Depth',
            motionVectorsTexture: 'Motion Vectors'
        };

        this.renderTargetList = candidateKeys.slice();
        this.renderTargetSelect.options = this.renderTargetList.map((k, i) => [i, displayNames[k] || k]);
        this.renderTargetSelect.selectedIndex = 0;
        this.selectedRenderTargetIndex = 0;
    }

    async initialize() {
        await this.sceneRenderer.initialize({
            extent: app.renderContext.swapChain.extent,
            format: ImageFormat.eR16G16B16A16Sfloat
        });
    }

    onDestroy() {
        this.sceneRenderer.dispose();
    }

    updateTexture() {
        // Pick the texture from the scene renderer based on the current selection.
        let tex: Texture | undefined = undefined;

        if (this.renderTargetList.length > 0) {
            const key = this.renderTargetList[this.selectedRenderTargetIndex] ?? 'finalOutputTexture';
            // access dynamically; SceneRenderer declares these fields
            tex = this.sceneRenderer[key].texture.asset!;
        }

        // Fallback to lighting output if selected texture is missing
        if (!tex) {
            tex = this.sceneRenderer.finalOutputTexture.texture.asset!;
        }

        if (tex) {
            this.textureWidget.texture = new ImGUITexture(
                tex.imageView,
                tex.sampler
            );
        } else {
            // Clear or fallback: set to lighting output if available, else null
            const fallback = this.sceneRenderer.finalOutputTexture.texture.asset!;
            if (fallback) {
                this.textureWidget.texture = new ImGUITexture(
                    fallback.imageView,
                    fallback.sampler
                );
            } else {
                this.textureWidget.texture = null as any;
            }
        }
    }

    onRender() {
        if (this.renderingEnabled) {
            // Build camera list from world each frame so new/destroyed cameras are reflected
            const world = this.world;
            if (!world) return;
            const cameras = world.queryAll(CameraComponent);
            // include a 0 entry for viewport-local camera
            this.cameraEntityList = [0 as Entity, ...cameras];

            // Build display names for select field
            const options: UISelectOption<number>[] = this.cameraEntityList.map((e, i) => {
                if (e === 0) return [i, '(Viewport Camera)'];
                const ac = world.getComponent(e, ActorComponent);
                if (ac && ac.actor) return [i, `${ac.actor.getName()} [${e}]`];
                return [i, `Entity ${e}`];
            });

            // Update UISelectField options and keep selected index consistent
            const prevSelected = this.selectedCameraEntity;
            this.cameraSelect.options = options;
            const newIndex = this.cameraEntityList.indexOf(prevSelected);
            this.cameraSelect.selectedIndex = newIndex >= 0 ? newIndex : 0;
            // Ensure selectedCameraEntity matches the UI
            this.selectedCameraEntity = this.cameraEntityList[this.cameraSelect.selectedIndex || 0] ?? (0 as Entity);

            // Camera cut handling (switching cameras): reset previous camera matrices so motion vectors don't streak.
            if (this.selectedCameraEntity !== this.lastSelectedCameraEntity) {
                this.sceneRenderer.invalidatePreviousCamera();
                this.lastSelectedCameraEntity = this.selectedCameraEntity;
            }

            // Render-target options are static and were built in the constructor. We do
            // not rebuild them every frame. If a selected texture isn't initialized yet,
            // updateTexture() will fall back to the lighting output.

            // Choose which camera to use for rendering
            let useCamera: Camera = this.camera;
            let useCameraPosition: Vec3 = this.cameraTransform.position;
            let useCameraView: Mat4 = mat4tmp.set(this.cameraTransform.getTransform()).inverse();

            if (this.selectedCameraEntity && world.isAlive(this.selectedCameraEntity) && world.hasComponent(this.selectedCameraEntity, CameraComponent)) {
                const cc = world.getComponent(this.selectedCameraEntity, CameraComponent)!;
                useCamera = cc.camera;

                // If camera component wants to inherit the screen aspect ratio, update it now
                const extent = this.window.extent;
                try {
                    if (cc.inheritScreenAspectRatio) {
                        useCamera.aspectRatio = extent.x / extent.y;
                        useCamera.updateProjection();
                    }
                } catch (e) {
                    // ignore any projection update errors
                }

                // Extract transform for view and position
                const tc = world.getComponent(this.selectedCameraEntity, TransformComponent);
                if (tc) {
                    useCameraView = mat4tmp.set(tc.getTransform()).inverse();
                    useCameraPosition = tc.position;
                }
            } else {
                // keep viewport's camera; ensure aspect ratio is up to date when extent changes
                // handled below when extent changed

                // Position the viewport-local camera on a circular orbit around the origin
                // at radius 3 (in the XZ plane). This makes the camera rotate around the
                // scene's center point. We use the system time for a smooth absolute-time
                // based rotation.
                const radius = 3.5;
                const height = 0; // vertical offset of the camera
                const t = Date.now() * 0.0001; // seconds

                const x = Math.cos(t) * radius;
                const z = Math.sin(t) * radius;

                this.cameraTransform.position.set(x, height, z);
                // Look at the origin (scene center)
                this.cameraTransform.lookAt(new Vec3(0, 0, 0), Vec3.UP);

                // Recompute view matrix and camera position from updated transform
                useCameraView = mat4tmp.set(this.cameraTransform.getTransform()).inverse();
                useCameraPosition = this.cameraTransform.position;
            }

            const commandBuffer = app.renderContext.getCurrentCommandBuffer()

            super.onRender();

            const newExtent = this.window.extent;

            if ((newExtent.x > 0 && newExtent.y > 0) && (newExtent.x !== this.lastExtent.x || newExtent.y !== this.lastExtent.y)) {
                this.lastExtent.set(newExtent);
                this.sceneRenderer.setExtent(new UVec2(newExtent).multiply(new UVec2(app.renderContext.displayScale)));
                this.textureWidget.extent = newExtent;

                this.updateTexture();

                // If using viewport-local camera, update its aspect
                if (!this.selectedCameraEntity || this.selectedCameraEntity === 0) {
                    this.camera.aspectRatio = newExtent.x / newExtent.y;
                    this.camera.updateProjection();
                }
            }

            this.sceneRenderer.run({
                world,
                camera: useCamera,
                cameraPosition: useCameraPosition,
                cameraView: useCameraView,
                commandBuffer,
                renderSettings: {
                    useSsao: this.useSsao,
                    useHdr: this.useHdr,
                    exposure: this.exposure
                }
            });
        }
        else {
            super.onRender();
        }
    }

}