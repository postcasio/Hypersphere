import {RenderContext} from "./RenderContext";
import {SceneRenderer} from "./render/SceneRenderer";
import type {Layer} from "./Layer";
import {Library} from "./library/Library";
// explicitly import stuff that registers types
import "./assets";
import "./actors";
import "./hypergraph/types";

import type {Editor} from "./editor/Editor";
import {registerNativeClasses} from "./hypergraph/nativeClasses";

export class Game {
    renderContext: RenderContext = new RenderContext();
    running: boolean = false;
    layerStack: Layer[] = [];
    library!: Library;
    editor?: Editor;

    async initialize() {
        app.window.title = "Test Game";

        registerNativeClasses();

        Library.importNativeAssets();

        await this.renderContext.initialize();

        await SceneRenderer.initialize();

        app.onUpdate(this.onUpdate);
        app.onRender(this.onRender);

        app.renderContext.swapChain.onInvalidated(this.onSwapChainInvalidated);

        console.log("Game initialized");
    }

    async start(postInitialize?: () => void | Promise<void>) {
        await this.initialize();

        if (postInitialize) {
            await postInitialize();
        }

        this.running = true;
    }

    onUpdate = (delta: number) => {
        if (!this.running) {
            return;
        }

        for (const layer of this.layerStack) {
            layer.onUpdate(delta);
        }
    }

    onRender = () => {
        if (!this.running) {
            return;
        }

        for (const layer of this.layerStack) {
            layer.onRender();
        }

        const commandBuffer = app.renderContext.getCurrentCommandBuffer();

        this.renderContext.globalSamplers.updateDescriptorSet();
        this.renderContext.globalCubeSamplers.updateDescriptorSet();

        app.renderContext.renderImGui(commandBuffer)

        this.renderContext.presentPass.run({descriptorSet: this.renderContext.presentDescriptorSet});
    }

    onSwapChainInvalidated = () => {
        this.renderContext.updateUiTexture();

        for (const layer of this.layerStack) {
            layer.onSwapChainInvalidated();
        }
    }

    async addLayer(layer: Layer) {
        this.layerStack.push(layer);
        await layer.onAttach(this);
    }

    async removeLayer(layer: Layer) {
        const index = this.layerStack.indexOf(layer);
        if (index !== -1) {
            this.layerStack.splice(index, 1);
            await layer.onDetach(this);
        }
    }

    setLibrary(library: Library) {
        this.library = library;
    }
}