// filepath: /Users/dominic/CLionProjects/Hypersphere/game/src/geometry/BoxGeometry.ts
import {Geometry} from "./Geometry"; // changed from type-only import to value import
import {MaterialInstance} from "../assets/MaterialInstance";
import {vertexBufferLayout} from "../RenderContext";

// Face options for box geometry
export interface BoxGeometryOptionsSingleMaterial {
    width: number;
    height: number;
    depth: number;
    // materialInstance is optional now
    materialInstance?: MaterialInstance;
}

export interface BoxGeometryOptionsMultiMaterial {
    width: number;
    height: number;
    depth: number;
    // materialInstances may be undefined or an empty array. If empty, geometry will use material index 0 for all submeshes.
    materialInstances?: MaterialInstance[]; // Expect exactly 6 materialInstances when provided and non-empty
}

export type BoxGeometryOptions = BoxGeometryOptionsSingleMaterial | BoxGeometryOptionsMultiMaterial;

// Generates a unit box centered at origin; later scaled by width/height/depth.
// Face order: +X, -X, +Y, -Y, +Z, -Z (6 faces)
// Each face: 4 unique vertices (to allow per-face normals/tangents) and 2 triangles (6 indices)

export class BoxGeometry extends Geometry {
    constructor(options: BoxGeometryOptions) {
        if (options.width <= 0 || options.height <= 0 || options.depth <= 0) {
            throw new Error(`BoxGeometry dimensions must be > 0. Received width=${options.width}, height=${options.height}, depth=${options.depth}`);
        }

        // Determine materialInstances per face
        let materialInstances: MaterialInstance[];
        if ("materialInstance" in options && (options as any).materialInstance !== undefined) {
            const m = (options as BoxGeometryOptionsSingleMaterial).materialInstance as MaterialInstance;
            materialInstances = [m, m, m, m, m, m];
        } else {
            const mats = (options as BoxGeometryOptionsMultiMaterial).materialInstances;
            // allow undefined or empty materialInstances array: empty means "no materialInstances provided"
            if (!mats || mats.length === 0) {
                materialInstances = [];
            } else {
                if (mats.length !== 6) {
                    throw new Error(`BoxGeometry requires exactly 6 materialInstances when providing an array, got ${mats.length}`);
                }
                materialInstances = mats.slice();
            }
        }

        // We build a box with unique vertices per face (no sharing to preserve per-face normals)
        const VERTICES_PER_FACE = 4;
        const INDICES_PER_FACE = 6;
        const FACE_COUNT = 6;
        const vertexCount = VERTICES_PER_FACE * FACE_COUNT; // 24
        const indexCount = INDICES_PER_FACE * FACE_COUNT;    // 36

        const verticesBuffer = new ArrayBuffer(vertexCount * vertexBufferLayout.stride);
        const indicesBuffer = new ArrayBuffer(indexCount * Uint32Array.BYTES_PER_ELEMENT);

        super(verticesBuffer, indicesBuffer, materialInstances);

        // Helper to assign axis component by index (0=x,1=y,2=z)
        function setAxis(vec: Vec3, axis: number, value: number) {
            if (axis === 0) vec.x = value; else if (axis === 1) vec.y = value; else vec.z = value;
        }

        // Index writing helpers
        const indicesArray = new Uint32Array(this.indices);
        let nextVertex = 0;
        let nextIndex = 0;

        // Build a plane replicating C++ BuildPlane with gridX=gridY=1
        const buildPlane = (u: number, v: number, w: number, udir: number, vdir: number,
                            width: number, height: number, depth: number, materialIndex: number) => {
            const gridX = 1, gridY = 1; // single segment per face
            const segmentWidth = width / gridX;
            const segmentHeight = height / gridY;
            const widthHalf = width / 2;
            const heightHalf = height / 2;
            const depthHalf = depth / 2;
            const gridX1 = gridX + 1;
            const gridY1 = gridY + 1;

            const verticesStart = nextVertex;
            const indicesStart = nextIndex; // baseIndex for submesh
            let faceIndexCount = 0;

            for (let iy = 0; iy < gridY1; iy++) {
                const y = iy * segmentHeight - heightHalf;
                for (let ix = 0; ix < gridX1; ix++) {
                    const x = ix * segmentWidth - widthHalf;

                    // Position
                    const position = new Vec3();
                    setAxis(position, u, x * udir);
                    setAxis(position, v, y * vdir);
                    setAxis(position, w, depthHalf);

                    // Normal
                    const normal = new Vec3();
                    setAxis(normal, u, 0);
                    setAxis(normal, v, 0);
                    setAxis(normal, w, depth > 0 ? 1 : -1);

                    // UV
                    const uv = new Vec2(ix / gridX, iy / gridY);

                    const vertex = this.readVertex(nextVertex);
                    vertex.position = position;
                    vertex.normal = normal;
                    // Leave tangent/bitangent to be computed later
                    vertex.uv = uv;

                    nextVertex++;
                }
            }

            // Indices (two triangles per quad)
            for (let iy = 0; iy < gridY; iy++) {
                for (let ix = 0; ix < gridX; ix++) {
                    const a = verticesStart + ix + gridX1 * iy;
                    const b = verticesStart + ix + gridX1 * (iy + 1);
                    const c = verticesStart + (ix + 1) + gridX1 * (iy + 1);
                    const d = verticesStart + (ix + 1) + gridX1 * iy;

                    // Triangle 1: a b d
                    indicesArray[nextIndex++] = a;
                    indicesArray[nextIndex++] = b;
                    indicesArray[nextIndex++] = d;
                    // Triangle 2: b c d
                    indicesArray[nextIndex++] = b;
                    indicesArray[nextIndex++] = c;
                    indicesArray[nextIndex++] = d;
                    faceIndexCount += 6;
                }
            }

            // Add submesh (baseVertex always 0; indices reference global vertex space)
            // If no materialInstances were provided (materialInstances.length === 0) we must use material index 0
            // so shaders / render code that index into materialInstances don't crash. Otherwise use the requested index.
            const resolvedMaterialIndex = (materialInstances.length === 0) ? 0 : materialIndex;
            this.addSubmesh(0, indicesStart, faceIndexCount, resolvedMaterialIndex);
        };

        // Map the 6 faces using same parameterization as C++ implementation
        const W = options.width;
        const H = options.height;
        const D = options.depth;
        // +X, -X
        buildPlane(2, 1, 0, -1, -1, D, H,  W, 0); // px
        buildPlane(2, 1, 0,  1, -1, D, H, -W, 1); // nx
        // +Y, -Y
        buildPlane(0, 2, 1,  1,  1, W, D,  H, 2); // py
        buildPlane(0, 2, 1,  1, -1, W, D, -H, 3); // ny
        // +Z, -Z
        buildPlane(0, 1, 2,  1, -1, W, H,  D, 4); // pz
        buildPlane(0, 1, 2, -1, -1, W, H, -D, 5); // nz

        // Compute tangents once all faces + indices are populated
        this.calculateTangents();
    }
}
