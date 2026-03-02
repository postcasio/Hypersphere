import {Geometry} from "./Geometry";
import {MaterialInstance} from "../assets/MaterialInstance";
import {vertexBufferLayout} from "../RenderContext";

export interface SphereGeometryOptionsSingleMaterial {
    radius: number;
    widthSegments?: number; // longitudinal segments (default 32)
    heightSegments?: number; // latitudinal segments (default 16)
    phiStart?: number; // longitude start (radians)
    phiLength?: number; // longitude sweep (radians)
    thetaStart?: number; // latitude start (radians)
    thetaLength?: number; // latitude sweep (radians)
    materialInstance: MaterialInstance;
}

export interface SphereGeometryOptionsMultiMaterial {
    radius: number;
    widthSegments?: number;
    heightSegments?: number;
    phiStart?: number;
    phiLength?: number;
    thetaStart?: number;
    thetaLength?: number;
    materialInstances: MaterialInstance[]; // split by longitude slices
}

export type SphereGeometryOptions = SphereGeometryOptionsSingleMaterial | SphereGeometryOptionsMultiMaterial;

export class SphereGeometry extends Geometry {
    constructor(options: SphereGeometryOptions) {
        const radius = options.radius;
        if (radius <= 0) throw new Error(`SphereGeometry radius must be > 0. Received ${radius}`);

        const widthSegments = Math.max(3, Math.floor((options as any).widthSegments ?? 32));
        const heightSegments = Math.max(2, Math.floor((options as any).heightSegments ?? 16));

        const phiStart = (options as any).phiStart ?? 0.0;
        const phiLength = (options as any).phiLength ?? (Math.PI * 2.0);
        const thetaStart = (options as any).thetaStart ?? 0.0;
        const thetaLength = (options as any).thetaLength ?? Math.PI;

        // MaterialInstances
        let materialInstances: MaterialInstance[];
        let multiMaterial = false;
        if ("materialInstance" in options) {
            materialInstances = [options.materialInstance];
        } else {
            if (!options.materialInstances || options.materialInstances.length === 0) throw new Error("SphereGeometry requires at least one materialInstance");
            materialInstances = options.materialInstances.slice();
            multiMaterial = materialInstances.length > 1;
            if (multiMaterial && (widthSegments % materialInstances.length !== 0)) {
                throw new Error(`When providing multiple materialInstances, widthSegments (${widthSegments}) must be divisible by materialInstances.length (${materialInstances.length})`);
            }
        }

        // Vertex / index counts
        const verticesPerRing = widthSegments + 1; // duplicate last vertex for seam
        const vertexCount = 2 + (heightSegments - 1) * verticesPerRing; // north pole + rings + south pole
        const indexCount = 6 * widthSegments * (heightSegments - 1); // derived: top + middle + bottom

        const verticesBuffer = new ArrayBuffer(vertexCount * vertexBufferLayout.stride);
        const indicesBuffer = new ArrayBuffer(indexCount * Uint32Array.BYTES_PER_ELEMENT);

        super(verticesBuffer, indicesBuffer, materialInstances);

        const indicesArray = new Uint32Array(this.indices);
        let nextVertex = 0;
        let nextIndex = 0;

        // Helper to write a vertex
        const writeVertex = (pos: Vec3, normal: Vec3, uv: Vec2) => {
            const v = this.readVertex(nextVertex);
            v.position = pos;
            v.normal = normal;
            v.uv = uv;
            nextVertex++;
        };

        // North pole
        const north = new Vec3(0, radius, 0);
        const northNormal = new Vec3(0, 1, 0);
        writeVertex(north, northNormal, new Vec2(0.5, 0.0));

        // Rings
        for (let y = 1; y <= heightSegments - 1; y++) {
            const v = y / heightSegments;
            const theta = thetaStart + v * thetaLength; // 0..PI

            const sinTheta = Math.sin(theta);
            const cosTheta = Math.cos(theta);

            for (let x = 0; x <= widthSegments; x++) {
                const u = x / widthSegments;
                const phi = phiStart + u * phiLength; // 0..2PI

                const sinPhi = Math.sin(phi);
                const cosPhi = Math.cos(phi);

                const px = radius * sinTheta * cosPhi;
                const py = radius * cosTheta;
                const pz = radius * sinTheta * sinPhi;

                const pos = new Vec3(px, py, pz);
                const normal = new Vec3(px, py, pz).normalize();
                const uv = new Vec2(u, v);

                writeVertex(pos, normal, uv);
            }
        }

        // South pole
        const south = new Vec3(0, -radius, 0);
        const southNormal = new Vec3(0, -1, 0);
        writeVertex(south, southNormal, new Vec2(0.5, 1.0));

        // Sanity check vertex count
        if (nextVertex !== vertexCount) {
            throw new Error(`SphereGeometry vertex count mismatch: expected ${vertexCount}, wrote ${nextVertex}`);
        }

        // Prepare material slicing bookkeeping
        const materialCount = materialInstances.length;
        const sliceWidth = multiMaterial ? (widthSegments / materialCount) : widthSegments;
        const matStart: number[] = new Array(materialCount).fill(-1);
        const matCount: number[] = new Array(materialCount).fill(0);

        // Index helpers
        const northIndex = 0;
        const southIndex = vertexCount - 1;

        const ringStart = (ring: number) => 1 + (ring - 1) * verticesPerRing; // ring in [1, heightSegments-1]

        // Top cap
        const topRing = 1;
        for (let i = 0; i < widthSegments; i++) {
            const a = northIndex;
            const b = ringStart(topRing) + i;
            const c = ringStart(topRing) + i + 1;

            // determine material by segment i
            const matIndex = multiMaterial ? Math.floor(i / sliceWidth) : 0;
            if (matStart[matIndex] === -1) matStart[matIndex] = nextIndex;

            // reversed winding: a, c, b (was a, b, c)
            indicesArray[nextIndex++] = a;
            indicesArray[nextIndex++] = c;
            indicesArray[nextIndex++] = b;
            matCount[matIndex]! += 3;
        }

        // Middle
        for (let y = 1; y < heightSegments - 1; y++) {
            const current = ringStart(y);
            const next = ringStart(y + 1);

            for (let i = 0; i < widthSegments; i++) {
                const a = current + i;
                const b = next + i;
                const c = next + i + 1;
                const d = current + i + 1;

                const matIndex = multiMaterial ? Math.floor(i / sliceWidth) : 0;
                if (matStart[matIndex] === -1) matStart[matIndex] = nextIndex;

                // reversed winding for first tri: a, d, b (was a, b, d)
                indicesArray[nextIndex++] = a;
                indicesArray[nextIndex++] = d;
                indicesArray[nextIndex++] = b;
                matCount[matIndex]! += 3;

                // reversed winding for second tri: b, d, c (was b, c, d)
                indicesArray[nextIndex++] = b;
                indicesArray[nextIndex++] = d;
                indicesArray[nextIndex++] = c;
                matCount[matIndex]! += 3;
            }
        }

        // Bottom cap
        const lastRing = heightSegments - 1;
        for (let i = 0; i < widthSegments; i++) {
            const a = ringStart(lastRing) + i;
            const b = ringStart(lastRing) + i + 1;
            const c = southIndex;

            const matIndex = multiMaterial ? Math.floor(i / sliceWidth) : 0;
            if (matStart[matIndex] === -1) matStart[matIndex] = nextIndex;

            // Ensure outward-facing winding for bottom cap: a, b, c
            indicesArray[nextIndex++] = a;
            indicesArray[nextIndex++] = b;
            indicesArray[nextIndex++] = c;
            matCount[matIndex]! += 3;
        }

        if (nextIndex !== indexCount) {
            throw new Error(`SphereGeometry index count mismatch: expected ${indexCount}, wrote ${nextIndex}`);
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
