import {Asset} from "./Asset";
import type {Geometry} from "../geometry/Geometry";
import type {Material} from "./Material";
import {EDITOR_PROPERTIES_FOR, type EditorProperties, string} from "../editor/editor-properties";
import type {AssetID} from "./AssetID";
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
    materials: Material[]
}

export interface StaticMeshFromGeometryOptions {
    name: string,
    id: AssetID,
    geometry: Geometry
}

@Library.asset
export class StaticMesh extends Asset {
    vertices: Buffer;
    indices: Buffer;
    submeshes: StaticMeshSubmesh[];
    materials: Material[] = [];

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

        this.materials = options.materials;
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
            materials: geometry.materials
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
        for (const material of this.materials) {
            material.dispose();
        }
    }

    setMaterial(slotIndex: number, material: Material) {
        if (slotIndex < 0 || slotIndex >= this.materials.length) {
            throw new Error(`Material slot index ${slotIndex} is out of bounds for StaticMesh with ${this.materials.length} material slots.`);
        }

        const currentMaterial = this.materials[slotIndex];

        if (currentMaterial && currentMaterial !== material) {
            currentMaterial.dispose();
        }

        this.materials[slotIndex] = material;
    }
}