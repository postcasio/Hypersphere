import {Geometry} from "./Geometry";
import {MaterialInstance} from "../assets/MaterialInstance";
import {vertexBufferLayout} from "../RenderContext";

export interface TorusGeometryOptionsSingleMaterial {
    majorRadius: number; // R
    minorRadius: number; // r
    radialSegments?: number; // along the main ring (default 32)
    tubularSegments?: number; // around the tube (default 16)
    arcStart?: number; // start angle around main ring (radians)
    arcLength?: number; // sweep around main ring (radians)
    materialInstance: MaterialInstance;
}

export interface TorusGeometryOptionsMultiMaterial {
    majorRadius: number;
    minorRadius: number;
    radialSegments?: number;
    tubularSegments?: number;
    arcStart?: number;
    arcLength?: number;
    materialInstances: MaterialInstance[]; // split by radial segments
}

export type TorusGeometryOptions = TorusGeometryOptionsSingleMaterial | TorusGeometryOptionsMultiMaterial;

// Note: depends on Vec2/Vec3 helpers from the codebase (used in SphereGeometry). We re-use same external API.
export class TorusGeometry extends Geometry {
    constructor(options: TorusGeometryOptions) {
        const R = options.majorRadius;
        const r = options.minorRadius;

        if (R <= 0) throw new Error(`TorusGeometry majorRadius must be > 0. Received ${R}`);
        if (r <= 0) throw new Error(`TorusGeometry minorRadius must be > 0. Received ${r}`);
        if (r >= R) throw new Error(`TorusGeometry minorRadius should be less than majorRadius (r < R). Received r=${r}, R=${R}`);

        const radialSegments = Math.max(3, Math.floor((options as any).radialSegments ?? 32));
        const tubularSegments = Math.max(3, Math.floor((options as any).tubularSegments ?? 16));

        const arcStart = (options as any).arcStart ?? 0.0;
        const arcLength = (options as any).arcLength ?? (Math.PI * 2.0);
        if (arcLength <= 0) throw new Error(`TorusGeometry arcLength must be > 0. Received ${arcLength}`);

        // Treat ~2π as closed (wrap indices); otherwise keep arc open (no wrap, duplicate end ring)
        const TAU = Math.PI * 2.0;
        const isClosedArc = Math.abs(arcLength - TAU) < 1e-6;

        // MaterialInstances
        let materialInstances: MaterialInstance[];
        let multiMaterial = false;
        if ("materialInstance" in options) {
            materialInstances = [options.materialInstance];
        } else {
            if (!options.materialInstances || options.materialInstances.length === 0) throw new Error("TorusGeometry requires at least one materialInstance");
            materialInstances = options.materialInstances.slice();
            multiMaterial = materialInstances.length > 1;
            // Note: materialInstances slice across radial *segments* (quads), not rings.
            if (multiMaterial && (radialSegments % materialInstances.length !== 0)) {
                throw new Error(`When providing multiple materialInstances, radialSegments (${radialSegments}) must be divisible by materialInstances.length (${materialInstances.length})`);
            }
        }

        // Vertex / index counts
        // Around tube: duplicate last vertex for seam
        const verticesPerRing = tubularSegments + 1;
        // Around main ring: if open arc, duplicate end ring so we can index i->i+1 without wrapping.
        const ringCount = isClosedArc ? radialSegments : (radialSegments + 1);
        const segmentCount = isClosedArc ? radialSegments : radialSegments; // quads along main ring

        const vertexCount = ringCount * verticesPerRing;
        const indexCount = 6 * segmentCount * tubularSegments; // each quad -> 2 tris -> 6 indices

        const verticesBuffer = new ArrayBuffer(vertexCount * vertexBufferLayout.stride);
        const indicesBuffer = new ArrayBuffer(indexCount * Uint32Array.BYTES_PER_ELEMENT);

        super(verticesBuffer, indicesBuffer, materialInstances);

        const indicesArray = new Uint32Array(this.indices);
        let nextVertex = 0;
        let nextIndex = 0;

        // Helper to write a vertex
        const writeVertex = (pos: any, normal: any, uv: any) => {
            const v = this.readVertex(nextVertex);
            v.position = pos;
            v.normal = normal;
            v.uv = uv;
            nextVertex++;
        };

        // Create vertices
        for (let i = 0; i < ringCount; i++) {
            // For closed arcs, rings go 0..radialSegments-1 (no duplicated end ring)
            // For open arcs, rings go 0..radialSegments (end ring duplicates final angle)
            const u = (ringCount === 1) ? 0.0 : (i / (ringCount - 1)); // 0..1 inclusive for open arcs
            const uAngle = arcStart + u * arcLength;
            const cosU = Math.cos(uAngle);
            const sinU = Math.sin(uAngle);

            for (let j = 0; j <= tubularSegments; j++) {
                const vFrac = j / tubularSegments; // 0..1
                const vAngle = vFrac * TAU;
                const cosV = Math.cos(vAngle);
                const sinV = Math.sin(vAngle);

                // Parametric torus formula
                const px = (R + r * cosV) * cosU;
                const py = (R + r * cosV) * sinU;
                const pz = r * sinV;

                const pos = new Vec3(px, py, pz);

                // Normal: vector from torus center line to point
                const nx = cosU * cosV;
                const ny = sinU * cosV;
                const normal = new Vec3(nx, ny, sinV).normalize();

                const uv = new Vec2(u, vFrac);

                writeVertex(pos, normal, uv);
            }
        }

        if (nextVertex !== vertexCount) {
            throw new Error(`TorusGeometry vertex count mismatch: expected ${vertexCount}, wrote ${nextVertex}`);
        }

        // Material slicing bookkeeping (based on segment index i)
        const materialCount = materialInstances.length;
        const sliceWidth = multiMaterial ? (segmentCount / materialCount) : segmentCount;
        const matStart: number[] = new Array(materialCount).fill(-1);
        const matCount: number[] = new Array(materialCount).fill(0);

        // Index generation
        const ringIndex = (ring: number, seg: number) => ring * verticesPerRing + seg;

        for (let i = 0; i < segmentCount; i++) {
            const nextRing = isClosedArc ? ((i + 1) % radialSegments) : (i + 1);

            for (let j = 0; j < tubularSegments; j++) {
                const a = ringIndex(i, j);
                const b = ringIndex(nextRing, j);
                const c = ringIndex(nextRing, j + 1);
                const d = ringIndex(i, j + 1);

                const matIndex = multiMaterial ? Math.floor(i / sliceWidth) : 0;
                if (matStart[matIndex] === -1) matStart[matIndex] = nextIndex;

                // Triangles: a, b, d and b, c, d (consistent outward winding)
                indicesArray[nextIndex++] = a;
                indicesArray[nextIndex++] = b;
                indicesArray[nextIndex++] = d;
                matCount[matIndex]! += 3;

                indicesArray[nextIndex++] = b;
                indicesArray[nextIndex++] = c;
                indicesArray[nextIndex++] = d;
                matCount[matIndex]! += 3;
            }
        }

        if (nextIndex !== indexCount) {
            throw new Error(`TorusGeometry index count mismatch: expected ${indexCount}, wrote ${nextIndex}`);
        }

        // Create submeshes
        if (!multiMaterial) {
            this.addSubmesh(0, 0, indexCount, 0);
        } else {
            for (let m = 0; m < materialCount; m++) {
                if (matCount[m] === 0) continue;
                const start = matStart[m] === -1 ? 0 : matStart[m]!;
                this.addSubmesh(0, start, matCount[m]!, m);
            }
        }

        this.calculateTangents();
    }
}
