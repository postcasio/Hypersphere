import {AssetID, Texture, TextureType} from "../assets";
import {Color} from "../Color";
import type {AssetRef} from "../assets/AssetRef";

export interface BindlessTexture {
    index: number;
    texture: AssetRef<Texture>;
    textureSet: BindlessTextureSet;
    ready: boolean;

    dispose(): void;
    get(): Texture;
}

export class BindlessTextureSet {
    private maxTextures: number;
    // slots holds entries at their stable indices (null when freed)
    slots: (BindlessTexture | null)[];
    // LIFO stack of free indices to reuse
    private freeIndices: number[];
    // pending write indices (use a Set for dedupe)
    private pendingWriteIndices: Set<number>;
    // pending removals per frame index => array of texture indices to remove
    private pendingRemovals: Map<number, number[]>;
    private descriptorSet: DescriptorSet;
    private binding: number;
    private isUpdating: boolean;
    private updateAllPending: boolean;
    private invalidTexture: Texture;
    private textureType: TextureType

    constructor(descriptorSet: DescriptorSet, binding: number = 0, maxTextures: number = 1024, textureType: TextureType) {
        this.maxTextures = maxTextures;
        this.slots = [];
        this.freeIndices = [];
        this.pendingWriteIndices = new Set();
        this.pendingRemovals = new Map();
        this.descriptorSet = descriptorSet;
        this.binding = binding;
        this.isUpdating = false;
        this.updateAllPending = false;
        this.invalidTexture = Texture.createFromColor({
            name: "BindlessInvalidTexture",
            id: new AssetID(),
            color: Color.TRANSPARENT,
            extent: new UVec2(1, 1),
            format: ImageFormat.eR8G8B8A8Unorm,
            type: textureType
        });
        this.textureType = textureType;
    }

    setDescriptorSet(descriptorSet: DescriptorSet, binding: number = 0) {
        this.descriptorSet = descriptorSet;
        this.binding = binding;
        this.updateAllPending = true;
    }

    /**
     * Process any removals scheduled for `frameIndex` and then upload pending descriptor writes.
     * Must be called once per frame with the current frame index.
     */
    updateDescriptorSet() {
        // First, remove textures that were scheduled to be removed at this frame index.
        this._processPendingRemovals(app.renderContext.swapChain.currentImageIndex);

        if (this.pendingWriteIndices.size === 0) return; // no pending changes

        const fallback = this.invalidTexture;

        const pending = Array.from(this.pendingWriteIndices).sort((a, b) => a - b);

        if (this.updateAllPending) {
            // Update all slots
            pending.length = 0;
            for (let i = 0; i < this.slots.length; i++) {
                pending.push(i);
            }
            this.updateAllPending = false;
        }

        const writes: DescriptorSetWrite[] = [];

        for (const idx of pending) {
            // ensure we only create writes for indices where we have valid descriptor info
            const s = this.slots[idx];
            let imageView: ImageView | undefined;
            let sampler: Sampler | undefined;

            if (s && this.textureType == TextureType.TextureCube) {
                imageView = s.texture.asset!.cubemapImageView!;
                sampler = s.texture.asset!.sampler;

                s.ready = true;
            } else if (s) {
                imageView = s.texture.asset!.imageView;
                sampler = s.texture.asset!.sampler;

                s.ready = true;
            } else {
                imageView = fallback.imageView;
                sampler = fallback.sampler;
            }

            writes.push({
                binding: this.binding,
                arrayElement: idx,
                type: DescriptorType.eCombinedImageSampler,
                data: [{imageView, sampler}]
            });
        }


        this.descriptorSet.update(writes);

        this.pendingWriteIndices.clear();
    }

    /**
     * Remove all textures that were scheduled to be removed at the provided frame index.
     * This performs the actual slot nulling and queues descriptor updates for the freed slots.
     */
    private _processPendingRemovals(frameIndex: number) {
        const arr = this.pendingRemovals.get(frameIndex);
        if (!arr || arr.length === 0) return;

        for (const index of arr) {
            // if already removed, skip
            if (index < 0 || index >= this.slots.length) continue;
            if (this.slots[index] == null) continue;

            // Mark slot as removed and queue update. Keep index stable for others.
            this.slots[index] = null;

            // Avoid duplicate free entries
            if (!this.freeIndices.includes(index)) {
                this.freeIndices.push(index);
            }

            // Ensure descriptor will be updated to fallback for this index
            this.pendingWriteIndices.add(index);
        }

        // done with this frame's removals
        this.pendingRemovals.delete(frameIndex);
    }

    addTexture(texture: AssetRef<Texture>): BindlessTexture {
        // reuse an index if available, otherwise append
        let index: number;
        if (this.freeIndices.length > 0) {
            index = this.freeIndices.pop()!;
        } else {
            if (this.slots.length >= this.maxTextures) {
                throw new Error("Exceeded maximum number of bindless textures");
            }
            index = this.slots.length;
            this.slots.push(null);
        }

        const bt: BindlessTexture = {
            index,
            texture,
            textureSet: this,
            ready: false,

            dispose: () => {
                this.removeTexture(bt);
            },
            get: () => {
                return bt.texture.asset!;
            }
        };

        this.slots[index] = bt;
        this.pendingWriteIndices.add(index);

        return bt;
    }

    /**
     * Schedule removal of a bindless texture for a future frame index. The actual removal
     * will happen when `updateDescriptorSet()` is called for that frame.
     */
    removeTexture(bindlessTexture: BindlessTexture) {
        const index = bindlessTexture.index;
        if (index < 0 || index >= this.slots.length) return;
        if (this.slots[index] == null) return; // already removed

        const frameIndex = app.renderContext.swapChain.currentImageIndex;
        // schedule removal for the provided frame index
        const arr = this.pendingRemovals.get(frameIndex) || [];
        if (!arr.includes(index)) {
            arr.push(index);
            this.pendingRemovals.set(frameIndex, arr);
        }

        // mark the BindlessTexture as not ready immediately
        bindlessTexture.ready = false;
    }

    replaceTexture(bindlessTexture: BindlessTexture | undefined, newTexture: AssetRef<Texture>) {
        if (bindlessTexture) {
            this.removeTexture(bindlessTexture);
        }

        return this.addTexture(newTexture);
    }
}