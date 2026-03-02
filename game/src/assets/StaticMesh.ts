import {Asset} from "./Asset";
import type {Geometry} from "../geometry/Geometry";
import type {MaterialInstance} from "./MaterialInstance";
import {EDITOR_PROPERTIES_FOR, type EditorProperties, string} from "../editor/editor-properties";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";

export interface StaticMeshSubmesh {
    baseVertex: number,
    baseIndex: number,
    indexCount: number,
    materialIndex: number
}

export interface StaticMeshOptions {
    name: string,
    id: AssetID,
    vertices: ArrayBufferLike,
    indices: ArrayBufferLike,
    submeshes: StaticMeshSubmesh[]
    materialInstances: MaterialInstance[]
}

export interface StaticMeshFromGeometryOptions {
    name: string,
    id: AssetID,
    geometry: Geometry
}

@Library.assetClassRegistry.register({
    id: new AssetID('aaad1cc2-6d35-4d02-94d7-173b60afeaca'),
    name: 'StaticMesh',
    description: 'A static 3D mesh.',
    icon: UIIcon.ViewInAr
})
export class StaticMesh extends Asset {
    vertices: Buffer;
    indices: Buffer;
    submeshes: StaticMeshSubmesh[];
    materialInstances: MaterialInstance[] = [];

    constructor(options: StaticMeshOptions) {
        super(options.id, options.name);

        this.submeshes = options.submeshes;

        this.vertices = new Buffer({
            name: `StaticMesh_${this.name}_Vertices`,
            usage: BufferUsageFlags.eVertexBuffer | BufferUsageFlags.eTransferDst,
            size: options.vertices.byteLength
        });

        this.vertices.upload(options.vertices);

        this.indices = new Buffer({
            name: `StaticMesh_${this.name}_Indices`,
            usage: BufferUsageFlags.eIndexBuffer | BufferUsageFlags.eTransferDst,
            size: options.indices.byteLength
        });

        this.indices.upload(options.indices);

        this.materialInstances = options.materialInstances;
    }

    static fromGeometry(options: StaticMeshFromGeometryOptions): StaticMesh {
        const {geometry, name, id} = options;
        return new StaticMesh({
            name,
            id,
            vertices: geometry.vertices,
            indices: geometry.indices,
            submeshes: geometry.submeshes.map(sm => ({
                baseVertex: sm.baseVertex,
                baseIndex: sm.baseIndex,
                indexCount: sm.indexCount,
                materialIndex: sm.materialIndex
            })),
            materialInstances: geometry.materialInstances
        });
    }

    bind(cmd: CommandBuffer) {
        cmd.bindVertexBuffer(this.vertices);
        cmd.bindIndexBuffer(this.indices);
    }

    drawAllSubmeshes(cmd: CommandBuffer) {
        for (const submesh of this.submeshes) {
            cmd.drawIndexed(submesh.indexCount, 1, submesh.baseIndex, submesh.baseVertex, 0);
        }
    }

    static [EDITOR_PROPERTIES_FOR('StaticMesh')](obj: StaticMesh): EditorProperties<StaticMesh> {
        return {
            name: 'StaticMesh',
            properties: [
                {key: 'name', name: 'Name', type: string({readOnly: true})},
            ]
        };
    }

    dispose() {
        for (const materialInstance of this.materialInstances) {
            materialInstance.dispose();
        }
    }

    clone(): Asset {
        return new StaticMesh({
            id: AssetID.Null,
            name: this.name,
            vertices: this.vertices.download(),
            indices: this.indices.download(),
            submeshes: this.submeshes.map(sm => ({...sm})),
            materialInstances: this.materialInstances.map(mi => mi.clone())
        });
    }

    setMaterialInstance(slotIndex: number, materialInstance: MaterialInstance) {
        if (slotIndex < 0 || slotIndex >= this.materialInstances.length) {
            throw new Error(`Material slot index ${slotIndex} is out of bounds for StaticMesh with ${this.materialInstances.length} material slots.`);
        }

        const currentInstance = this.materialInstances[slotIndex];

        if (currentInstance && currentInstance !== materialInstance) {
            currentInstance.dispose();
        }

        this.materialInstances[slotIndex] = materialInstance;
    }
}