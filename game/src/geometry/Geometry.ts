import {MaterialInstance} from "../assets/MaterialInstance";
import {arrayOf} from "../StructDesc";
import {type Vertex, vertexBufferLayout, VertexDesc} from "../RenderContext";

export interface GeometrySubmesh {
    baseVertex: number;
    baseIndex: number;
    indexCount: number;
    materialIndex: number;
}

const p0tmp = new Vec3();
const p1tmp = new Vec3();
const p2tmp = new Vec3();
const w0tmp = new Vec2();
const w1tmp = new Vec2();
const w2tmp = new Vec2();
const e1tmp = new Vec3();
const e2tmp = new Vec3();
const ttmp = new Vec3();
const btmp = new Vec3();

const ntmp = new Vec3();
const vec3tmp1 = new Vec3();
const vec3tmp2 = new Vec3();
const vec3tmp3 = new Vec3();

export class Geometry {
    readonly vertexCount: number;
    readonly indexCount: number;
    readonly vertices: ArrayBuffer; // Raw interleaved vertex data
    readonly indices: ArrayBuffer;  // Raw index data
    readonly submeshes: GeometrySubmesh[] = [];
    readonly materialInstances: MaterialInstance[] = [];
    readonly vertexView: ReturnType<ReturnType<typeof arrayOf<typeof VertexDesc>>["create"]>;
    readonly indexView: DataView;

    constructor(vertices: ArrayBuffer, indices: ArrayBuffer, materialInstances: MaterialInstance[]) {
        this.vertices = vertices;
        this.vertexCount = vertices.byteLength / vertexBufferLayout.stride;
        this.indices = indices;
        this.indexCount = indices.byteLength / Uint32Array.BYTES_PER_ELEMENT;

        this.vertexView = arrayOf(VertexDesc, this.vertexCount, { alignment: 'tight' }).create(this.vertices);
        this.indexView = new DataView(this.indices);

        this.materialInstances = materialInstances;
    }

    addSubmesh(baseVertex: number, baseIndex: number, indexCount: number, materialIndex: number): void {
        this.submeshes.push({
            baseVertex,
            baseIndex,
            indexCount,
            materialIndex
        });
    }

    readVertex(index: number): Vertex {
        return this.vertexView[index]!;
    }

    readIndex(index: number): number {
        return this.indexView.getUint32(index * Uint32Array.BYTES_PER_ELEMENT, true);
    }

    calculateTangents() {
        for (const submesh of this.submeshes) {
            for (let startIndex = submesh.baseIndex; startIndex < submesh.baseIndex + submesh.indexCount; startIndex += 3) {
                const v0 = this.readVertex(this.readIndex(startIndex));
                const v1 = this.readVertex(this.readIndex(startIndex + 1));
                const v2 = this.readVertex(this.readIndex(startIndex + 2));

                p0tmp.set(v0.position);
                p1tmp.set(v1.position);
                p2tmp.set(v2.position);

                w0tmp.set(v0.uv);
                w1tmp.set(v1.uv);
                w2tmp.set(v2.uv);

                // e1 = p1 - p0
                e1tmp.set(p1tmp).subtract(p0tmp);
                // e2 = p2 - p0
                e2tmp.set(p2tmp).subtract(p0tmp);

                // x1 = w1.x - w0.x, x2 = w2.x - w0.x
                // y1 = w1.y - w0.y, y2 = w2.y - w0.y
                const x1 = w1tmp.x - w0tmp.x;
                const x2 = w2tmp.x - w0tmp.x;
                const y1 = w1tmp.y - w0tmp.y;
                const y2 = w2tmp.y - w0tmp.y;

                const r = 1.0 / (x1 * y2 - x2 * y1);

                // t = (e1 * y2 - e2 * y1) * r
                vec3tmp1.set(e1tmp).multiply(y2);
                vec3tmp2.set(e2tmp).multiply(y1);
                ttmp.set(vec3tmp1).subtract(vec3tmp2).multiply(r).normalize();
                // b = (e2 * x1 - e1 * x2) * r
                vec3tmp1.set(e2tmp).multiply(x1);
                vec3tmp2.set(e1tmp).multiply(x2);
                btmp.set(vec3tmp1).subtract(vec3tmp2).multiply(r).normalize();

                for (let i = 0; i < 3; i++) {
                    const vertex = this.readVertex(this.readIndex(startIndex + i));

                    ntmp.set(vertex.normal);

                    // (vec3tmp1) tmp = normalize(t - n * dot(n, t))
                    const ndott = ntmp.dot(ttmp);
                    vec3tmp1.set(ntmp).multiply(ndott);
                    vec3tmp2.set(ttmp).subtract(vec3tmp1);
                    vec3tmp1.set(vec3tmp2).normalize();

                    // (vec3tmp2) tmp2 = normalize(cross(n, t))
                    vec3tmp2.set(ntmp).cross(ttmp).normalize();

                    const test = vec3tmp2.dot(btmp);
                    const w = test < 0.0 ? -1.0 : 1.0;

                    // (vec3tmp3) bitangent = cross(n, tangent) * w
                    vec3tmp3.set(ntmp).cross(vec3tmp1).multiply(w);

                    vertex.tangent = vec3tmp1;
                    vertex.bitangent = vec3tmp3;
                }
            }
        }
    }
}
