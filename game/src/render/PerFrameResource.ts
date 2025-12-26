import type {ConstructorType, FirstArg} from "../types";

// We'll always use only the constructor's first parameter (if any).


export type PerFrameResourceOptions<C extends ConstructorType<any, any[]>> =
    ConstructorParameters<C> extends []
        ? { resource: C; resourceOptions?: undefined }
        : { resource: C; resourceOptions: FirstArg<C> };

export class PerFrameResource<C extends ConstructorType<any, any[]>> {
    resources: InstanceType<C>[] = [];
    dirty: boolean[] = [];

    constructor(options: PerFrameResourceOptions<C>) {
        const frameCount = app.renderContext.swapChain.imageCount;
        const arg = (options as any).resourceOptions as unknown;
        const args = arg === undefined ? [] : [arg];

        for (let i = 0; i < frameCount; i++) {
            // args is either [] or [firstArg]
            this.resources.push(new options.resource(...(args as unknown as any[])));
        }
    }

    current(): InstanceType<C> {
        return this.resources[app.renderContext.swapChain.currentImageIndex]!;
    }

    get(index: number): InstanceType<C> {
        return this.resources[index]!;
    }

    forEach(callback: (resource: InstanceType<C>, index: number) => void): void {
        this.resources.forEach(callback);
    }

    markDirty(n: number): void {
        this.dirty[n] = true;
    }

    clearDirty(n: number): void {
        this.dirty[n] = false;
    }

    isDirty(n: number): boolean {
        return this.dirty[n]!;
    }

    markAllDirty(): void {
        for (let i = 0; i < this.resources.length; i++) {
            this.dirty[i] = true;
        }
    }
}