import type {Texture} from "../assets";
import {Color} from "../Color";
import {World} from "../world/World";
import {StaticMeshComponent} from "../components/StaticMesh";
import type {Camera} from "../world/Camera";
import {type Infer, mat4, struct, type StructInstance} from "../StructDesc";
import {TransformComponent} from "../components/Transform";

interface GeometryBufferPassRunOptions {
    albedo: Texture;
    position: Texture;
    normal: Texture;
    depth: Texture;
    orm: Texture;
    motionVectors: Texture;
    offset?: IVec2;
    extent: UVec2;
    world: World;
    camera: Camera;
    sceneDescriptorSet: DescriptorSet;
    globalBindlessDescriptorSet: DescriptorSet;
    commandBuffer: CommandBuffer;
}

const mat4tmp = new Mat4(1.0);
const mat4tmpPrev = new Mat4(1.0);

export const ModelBufferDesc = struct({
    model: mat4(),
    prevModel: mat4(),
    normal: mat4()
});

export type ModelBuffer = StructInstance<Infer<typeof ModelBufferDesc>>;

export class GeometryBufferPass {
    framebuffer!: Framebuffer;

    modelBuffer: ModelBuffer = ModelBufferDesc.create();

    private prevModelByTransform = new WeakMap<TransformComponent, Mat4>();

    async initialize() {

    }

    run(options: GeometryBufferPassRunOptions) {
        const cmd = options.commandBuffer;

        cmd.pipelineBarrier({
            image: options.albedo.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });
        cmd.pipelineBarrier({
            image: options.position.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });
        cmd.pipelineBarrier({
            image: options.normal.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });
        cmd.pipelineBarrier({
            image: options.orm.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });
        cmd.pipelineBarrier({
            image: options.motionVectors.image,
            newLayout: ImageLayout.eColorAttachmentOptimal
        });
        cmd.pipelineBarrier({
            image: options.depth.image,
            newLayout: ImageLayout.eDepthStencilAttachmentOptimal
        });

        cmd.beginRendering({
            offset: options.offset ?? IVec2.ZERO,
            extent: options.extent,
            colorAttachments: [
                {
                    imageView: options.albedo.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                },
                {
                    imageView: options.position.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                },
                {
                    imageView: options.normal.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                },
                {
                    imageView: options.orm.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                },
                {
                    imageView: options.motionVectors.imageView,
                    loadOp: AttachmentLoadOp.eClear,
                    storeOp: AttachmentStoreOp.eStore,
                    clearColor: Color.BLACK
                }
            ],
            depthAttachment: {
                imageView: options.depth.imageView,
                loadOp: AttachmentLoadOp.eClear,
                storeOp: AttachmentStoreOp.eStore,
                clearDepth: 1.0
            }
        });

        cmd.setViewport(IVec2.ZERO, options.extent);
        cmd.setScissor(IVec2.ZERO, options.extent);

        for (const entity of options.world.queryAll(StaticMeshComponent)) {
            const smc = options.world.getComponent(entity, StaticMeshComponent)!;

            const mesh = smc.staticMesh;

            if (!mesh || !mesh.materialInstances.length) {
                continue;
            }

            const tc = options.world.getComponent(entity, TransformComponent);

            if (!tc) {
                continue;
            }

            mesh.bind(cmd);

            const model = tc.getTransform();
            this.modelBuffer.model = model;

            // Previous model matrix (defaults to current on first frame so velocity is 0)
            const prev = this.prevModelByTransform.get(tc);
            if (prev) {
                mat4tmpPrev.set(prev);
                this.modelBuffer.prevModel = mat4tmpPrev;
            } else {
                this.modelBuffer.prevModel = model;
            }

            mat4tmp.set(model).inverse().transpose();
            this.modelBuffer.normal = mat4tmp;

            for (const submesh of mesh.submeshes) {
                const materialInstance = mesh.materialInstances[submesh.materialIndex % mesh.materialInstances.length];

                if (!materialInstance) {
                    continue;
                }

                materialInstance.bind(cmd, options.globalBindlessDescriptorSet, options.sceneDescriptorSet, this.modelBuffer);

                cmd.drawIndexed(submesh.indexCount, 1, submesh.baseIndex, submesh.baseVertex, 0);
            }

            // Save a copy of the current matrix for next frame
            const store = prev ?? new Mat4(1.0);
            store.set(model);
            this.prevModelByTransform.set(tc, store);
        }

        cmd.endRendering();

        cmd.pipelineBarrier({
            image: options.albedo.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        cmd.pipelineBarrier({
            image: options.position.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        cmd.pipelineBarrier({
            image: options.normal.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        cmd.pipelineBarrier({
            image: options.orm.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        cmd.pipelineBarrier({
            image: options.motionVectors.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
        cmd.pipelineBarrier({
            image: options.depth.image,
            newLayout: ImageLayout.eShaderReadOnlyOptimal
        });
    }
}