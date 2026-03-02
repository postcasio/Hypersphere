// filepath: /Users/dominic/CLionProjects/Hypersphere/game/src/geometry/PlaneGeometry.ts
import {Geometry} from "./Geometry";
import {MaterialInstance} from "../assets/MaterialInstance";
import {vertexBufferLayout} from "../RenderContext";

export interface PlaneGeometryOptions {
    width: number;          // Size along X
    depth: number;          // Size along Z
    materialInstance: MaterialInstance;     // Single materialInstance for entire plane
    segmentsX?: number;     // Subdivisions along X (>=1)
    segmentsZ?: number;     // Subdivisions along Z (>=1)
}

// Plane oriented in XZ plane, centered at origin, normal +Y.
// Vertices laid out in a grid (segmentsX+1) by (segmentsZ+1).
// Two triangles per quad. UVs mapped [0,1] across X (u) and Z (v).
export class PlaneGeometry extends Geometry {
    constructor(options: PlaneGeometryOptions) {
        const {width, depth, materialInstance} = options;
        const segmentsX = options.segmentsX ?? 1;
        const segmentsZ = options.segmentsZ ?? 1;

        if (width <= 0 || depth <= 0) {
            throw new Error(`PlaneGeometry dimensions must be > 0. Received width=${width}, depth=${depth}`);
        }
        if (segmentsX < 1 || segmentsZ < 1) {
            throw new Error(`PlaneGeometry segments must be >= 1. Received segmentsX=${segmentsX}, segmentsZ=${segmentsZ}`);
        }

        const vertexCount = (segmentsX + 1) * (segmentsZ + 1);
        const indexCount = segmentsX * segmentsZ * 6; // 2 triangles per quad

        const verticesBuffer = new ArrayBuffer(vertexCount * vertexBufferLayout.stride);
        const indicesBuffer = new ArrayBuffer(indexCount * Uint32Array.BYTES_PER_ELEMENT);

        super(verticesBuffer, indicesBuffer, [materialInstance]);

        const indicesArray = new Uint32Array(this.indices);

        // Precompute sizes
        const halfWidth = width / 2;
        const halfDepth = depth / 2;
        const segmentWidth = width / segmentsX;
        const segmentDepth = depth / segmentsZ;

        // Write vertices
        let nextVertex = 0;
        for (let iz = 0; iz <= segmentsZ; iz++) {
            const z = iz * segmentDepth - halfDepth;
            for (let ix = 0; ix <= segmentsX; ix++) {
                const x = ix * segmentWidth - halfWidth;

                const vertex = this.readVertex(nextVertex);
                vertex.position = new Vec3(x, 0, z);
                vertex.normal = new Vec3(0, 1, 0); // Upward normal
                // Tangent/bitangent will be calculated later
                vertex.uv = new Vec2(ix / segmentsX, iz / segmentsZ);
                nextVertex++;
            }
        }

        // Write indices (consistent winding with BoxGeometry: a b d / b c d)
        let nextIndex = 0;
        const strideX = segmentsX + 1;
        for (let iz = 0; iz < segmentsZ; iz++) {
            for (let ix = 0; ix < segmentsX; ix++) {
                const a = ix + strideX * iz;
                const b = ix + strideX * (iz + 1);
                const c = (ix + 1) + strideX * (iz + 1);
                const d = (ix + 1) + strideX * iz;
                // Triangle 1
                indicesArray[nextIndex++] = a;
                indicesArray[nextIndex++] = b;
                indicesArray[nextIndex++] = d;
                // Triangle 2
                indicesArray[nextIndex++] = b;
                indicesArray[nextIndex++] = c;
                indicesArray[nextIndex++] = d;
            }
        }

        // Single submesh covers full index range, baseVertex=0
        this.addSubmesh(0, 0, indexCount, 0);

        // Compute tangents
        this.calculateTangents();
    }
}
