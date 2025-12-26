/**
 * Struct schema builder for defining binary struct layouts backed by an ArrayBuffer.
 * Alignment strategies supported: 'tight' | 'std140' | 'std430'.
 * Default initializers for primitives, arrays, and nested structs.
 * Builder API uses top-level functions: struct(), arrayOf(), f32(), etc.
 */

// Primitive runtime schema representation
type AlignmentMode = 'tight' | 'std140' | 'std430';

// Numeric typed array helpers
type NumericTypedArray = Float32Array | Float64Array | Int32Array | Uint32Array | Int8Array | Uint8Array;

interface NumericTypedArrayConstructor {
    new(buffer: ArrayBuffer, byteOffset: number, length: number): NumericTypedArray;
}

interface PrimitiveOps<T> {
    read(view: DataView, offset: number, target?: T): T;

    write(view: DataView, offset: number, value: T): void;

    createTypedArray?(buffer: ArrayBuffer, offset: number, length: number): NumericTypedArray;
}

abstract class BaseSchema {
    abstract readonly size: number; // size in bytes including any end padding
    abstract getBaseAlignment(mode: AlignmentMode): number;
}

class PrimitiveType<T> extends BaseSchema {
    readonly kind = 'primitive';
    readonly size: number;
    readonly ops: PrimitiveOps<T>;
    readonly label: string;
    readonly defaultValue: T | undefined;
    readonly description?: string;

    constructor(label: string, size: number, ops: PrimitiveOps<T>, options?: {
        defaultValue?: T;
        description?: string
    }) {
        super();
        this.label = label;
        this.size = size;
        this.ops = ops;
        this.defaultValue = options?.defaultValue;
        this.description = options?.description;
    }

    getBaseAlignment(_mode: AlignmentMode): number {
        return this.size === 1 ? 1 : this.size <= 4 ? 4 : this.size;
    }
}

export class ArraySchema<S extends Schema> extends BaseSchema {
    readonly kind = 'array';
    readonly element: S;
    readonly length: number;
    readonly stride: number; // bytes between elements
    readonly size: number; // stride * length
    readonly defaultValue: Infer<S>[] | Infer<S> | (() => Infer<S>) | undefined;
    readonly alignment: AlignmentMode;
    readonly description?: string;

    constructor(element: S, length: number, options: {
        alignment?: AlignmentMode;
        defaultValue?: Infer<S>[] | Infer<S> | (() => Infer<S>);
        description?: string
    } = {}) {
        super();
        const mode = options.alignment ?? 'std140';
        if (length <= 0 || !Number.isInteger(length)) throw new Error('Array length must be a positive integer');
        this.element = element;
        this.length = length;
        this.defaultValue = options.defaultValue;
        this.alignment = mode;
        this.description = options.description;
        // Determine stride based on alignment mode (use effective element size for nested structures)
        const baseAlign = element.getBaseAlignment(mode);
        const elemEffSize = effectiveSize(element, mode);
        if (mode === 'tight') {
            this.stride = elemEffSize;
        } else if (mode === 'std140') {
            // std140: array elements are rounded up to a multiple of 16 bytes
            this.stride = roundUp(elemEffSize, 16);
        } else { // std430
            // std430: array elements are rounded up to the element base alignment
            this.stride = roundUp(elemEffSize, baseAlign);
        }
        this.size = this.stride * length;
    }

    getBaseAlignment(mode: AlignmentMode): number {
        const elemAlign = this.element.getBaseAlignment(mode);
        if (mode === 'std140') return roundUp(elemAlign, 16);
        return elemAlign;
    }

    create(buffer?: ArrayBuffer, baseOffset = 0, opts: {
        initializeDefaults?: boolean
    } = {initializeDefaults: true}): ArrayInstance<S> {
        const totalSize = this.size;
        if (!buffer) buffer = new ArrayBuffer(totalSize + baseOffset);
        if (buffer.byteLength < totalSize + baseOffset) throw new Error('ArraySchema.create: Provided buffer too small');
        const view = new DataView(buffer);
        const length = this.length;
        const elementSchema = this.element;
        const arrMode: AlignmentMode = this.alignment;
        const stride = this.stride; // precomputed for construction mode
        if (elementSchema instanceof PrimitiveType && elementSchema.ops.createTypedArray && stride === elementSchema.size) {
            // Typed array fast path (numeric primitives only)
            const ta = elementSchema.ops.createTypedArray(buffer, baseOffset, length);
            // Apply defaults if requested and available
            if (opts.initializeDefaults) {
                const defSource = this.defaultValue;
                if (defSource !== undefined) {
                    if (typeof defSource === 'function') {
                        const v = (defSource as () => Infer<S>)();
                        for (let i = 0; i < length; i++) (ta as unknown as { [n: number]: Infer<S> })[i] = v;
                    } else if (Array.isArray(defSource)) {
                        for (let i = 0; i < length && i < defSource.length; i++) (ta as unknown as {
                            [n: number]: Infer<S>
                        })[i] = defSource[i]! as Infer<S>;
                    } else {
                        for (let i = 0; i < length; i++) (ta as unknown as { [n: number]: Infer<S> })[i] = defSource;
                    }
                } else if (elementSchema.defaultValue !== undefined) {
                    for (let i = 0; i < length; i++) (ta as unknown as {
                        [n: number]: Infer<S>
                    })[i] = elementSchema.defaultValue as unknown as Infer<S>;
                }
            }
            return ta as unknown as ArrayInstance<S>;
        }
        const arrObj = {length, buffer, _view: view} as ArrayInstance<S> & { buffer: ArrayBuffer; _view: DataView };
        for (let i = 0; i < length; i++) {
            const elemOffset = baseOffset + i * stride;
            defineAccessor(arrObj as unknown as Record<string, unknown>, i.toString(), elementSchema, buffer, view, elemOffset, arrMode);
        }
        if (opts.initializeDefaults) {
            const defSource = this.defaultValue;
            if (defSource !== undefined) {
                if (typeof defSource === 'function') {
                    const v = (defSource as () => Infer<S>)();
                    for (let i = 0; i < length; i++) assignArrayElement(elementSchema, arrObj, i, v);
                } else if (Array.isArray(defSource)) {
                    for (let i = 0; i < length && i < defSource.length; i++) assignArrayElement(elementSchema, arrObj, i, defSource[i]! as Infer<S>);
                } else {
                    for (let i = 0; i < length; i++) assignArrayElement(elementSchema, arrObj, i, defSource);
                }
            } else if (elementSchema instanceof PrimitiveType && elementSchema.defaultValue !== undefined) {
                for (let i = 0; i < length; i++) assignArrayElement(elementSchema, arrObj, i, elementSchema.defaultValue as unknown as Infer<S>);
            }
        }
        return arrObj;
    }
}

export type FieldMap = Record<string, Schema>;

type InferObject<F extends FieldMap> = { [K in keyof F]: Infer<F[K]> };

interface StructOptions<F extends FieldMap> {
    alignment?: AlignmentMode;
    defaults?: Partial<{ [K in keyof F]: unknown }>; // nested default objects
    description?: string;
}

export class StructSchema<F extends FieldMap = FieldMap> extends BaseSchema {
    readonly kind = 'struct';
    readonly fields: F;
    readonly order: (keyof F)[];
    readonly offsets: Partial<Record<keyof F, number>>;
    readonly alignmentMode: AlignmentMode;
    readonly structAlignment: number; // base alignment used when nested / arrays
    readonly size: number; // includes tail padding depending on mode
    readonly defaults?: StructOptions<F>['defaults'];
    readonly description?: string;

    constructor(fields: F, options: StructOptions<F> = {}) {
        super();
        this.fields = fields;
        this.order = Object.keys(fields) as (keyof F)[];
        this.alignmentMode = options.alignment ?? 'std140';
        this.defaults = options.defaults;
        this.description = options.description;
        this.offsets = {};
        let offset = 0;
        let maxAlign = 1;
        for (const key of this.order) {
            const fieldSchema = fields[key]!;
            const fieldAlign = fieldSchema.getBaseAlignment(this.alignmentMode);
            maxAlign = Math.max(maxAlign, fieldAlign);
            offset = roundUp(offset, fieldAlign);
            this.offsets[key] = offset;
            // Use effective field size for the current struct alignment mode (important for std140/std430)
            const fieldSize = effectiveSize(fieldSchema, this.alignmentMode);
            offset += fieldSize;
        }
        if (this.alignmentMode === 'std140') {
            this.structAlignment = roundUp(maxAlign, 16);
            this.size = roundUp(offset, this.structAlignment);
        } else if (this.alignmentMode === 'std430') {
            this.structAlignment = maxAlign;
            this.size = offset; // no tail padding
        } else { // tight
            this.structAlignment = maxAlign;
            this.size = offset;
        }
    }

    getBaseAlignment(mode: AlignmentMode): number {
        if (mode === 'std140') return roundUp(this.structAlignment, 16);
        return this.structAlignment;
    }

    create(buffer?: ArrayBuffer, baseOffset = 0, opts: {
        initializeDefaults?: boolean
    } = {initializeDefaults: true}): StructInstance<InferObject<F>> {
        const totalSize = this.size;
        if (!buffer) buffer = new ArrayBuffer(totalSize + baseOffset);
        if (buffer.byteLength < totalSize + baseOffset) throw new Error('StructSchema.create: Provided buffer too small');
        const view = new DataView(buffer);
        const result: Record<string, unknown> & { buffer: ArrayBuffer; _view: DataView } = {buffer, _view: view};
        for (const key of this.order) {
            const schema = this.fields[key]!;
            const fieldOffset = baseOffset + (this.offsets[key] as number);
            defineAccessor(result, key as string, schema, buffer, view, fieldOffset, this.alignmentMode);
        }
        if (opts.initializeDefaults) applyDefaults(this, result as unknown as StructInstance<InferObject<F>>);
        return result as unknown as StructInstance<InferObject<F>>;
    }

    describe(): {
        size: number;
        alignment: number;
        mode: AlignmentMode;
        fields: { name: string; offset: number; size: number }[]
    } {
        return {
            size: this.size,
            alignment: this.structAlignment,
            mode: this.alignmentMode,
            fields: this.order.map(k => ({
                name: k as string,
                offset: this.offsets[k] as number,
                size: this.fields[k]!.size
            }))
        };
    }

    /**
     * Build a VertexBufferLayout that matches this struct schema's field order and types.
     * Only float-based vertex field types are supported: f32, vec2, vec3.
     * Throws if an unsupported field type is encountered (e.g., integers, arrays, nested structs, vec4/matrices).
     */
    toVertexBufferLayout(): VertexBufferLayout {
        const elements: VertexBufferElementInit[] = [];
        for (const key of this.order) {
            const schema = this.fields[key]!;
            let type: VertexElementDataType | undefined;
            if (schema instanceof CompositePrimitiveType) {
                const label = schema.label;
                if (label === 'vec2') type = VertexElementDataType.Float2;
                else if (label === 'vec3') type = VertexElementDataType.Float3;
            } else if (schema instanceof PrimitiveType) {
                // Map only f32 to Float; others are not supported for vertex inputs right now
                const label = schema.label;
                if (label === 'f32') type = VertexElementDataType.Float;
            }
            if (type === undefined) {
                throw new Error(`StructSchema.toVertexBufferLayout: Unsupported field '${String(key)}' for vertex layout`);
            }
            elements.push({name: key as string, type});
        }
        return new VertexBufferLayout({elements});
    }
}

// Union of all schemas (StructDesc removed; functionality merged)
export type Schema =
    | PrimitiveType<any>
    | CompositePrimitiveType<VecValue>
    | ArraySchema<Schema>
    | StructSchema<FieldMap>;

// Infer TS type from schema
export type Infer<S extends Schema> = S extends PrimitiveType<infer P> ? P
    : S extends ArraySchema<infer A> ? Infer<A>[]
        : S extends StructSchema<infer F> ? { [K in keyof F]: Infer<F[K]> } : never;

export type StructInstance<T extends object> = T & { readonly buffer: ArrayBuffer; readonly _view: DataView };

// Array instance type exposed by ArraySchema.create
export type ArrayInstance<S extends Schema> = ArrayLike<Infer<S>> & { readonly length: number };

export function struct<F extends FieldMap>(fields: F, options: StructOptions<F> = {}): StructSchema<F> {
    return new StructSchema(fields, options);
}

export function arrayOf<S extends Schema>(schema: S, length: number, options: {
    defaultValue?: Infer<S>[] | Infer<S> | (() => Infer<S>);
    alignment?: AlignmentMode;
    description?: string
} = {}): ArraySchema<S> {
    return new ArraySchema(schema, length, options);
}

// Primitive builders with optional default value + description
export function f32(options?: { defaultValue?: number; description?: string }): PrimitiveType<number> {
    return primitiveFloat('f32', Float32Array, 4, options);
}

export function f64(options?: { defaultValue?: number; description?: string }): PrimitiveType<number> {
    return primitiveFloat('f64', Float64Array, 8, options);
}

export function i32(options?: { defaultValue?: number; description?: string }): PrimitiveType<number> {
    return primitiveInt('i32', Int32Array, 4, true, options);
}

export function u32(options?: { defaultValue?: number; description?: string }): PrimitiveType<number> {
    return primitiveInt('u32', Uint32Array, 4, false, options);
}

export function i8(options?: { defaultValue?: number; description?: string }): PrimitiveType<number> {
    return primitiveInt('i8', Int8Array, 1, true, options);
}

export function u8(options?: { defaultValue?: number; description?: string }): PrimitiveType<number> {
    return primitiveInt('u8', Uint8Array, 1, false, options);
}

export function bool(options?: { defaultValue?: boolean; description?: string }): PrimitiveType<boolean> {
    return new PrimitiveType<boolean>('bool', 1, {
        read: (view: DataView, offset: number) => view.getUint8(offset) !== 0,
        write: (view: DataView, offset: number, value: boolean) => view.setUint8(offset, value ? 1 : 0),
        // no typed-array fast path for bool to preserve type safety (booleans vs numeric typed arrays)
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

// Composite primitive type for vectors/matrices
type VecValue = IVec2 | IVec3 | IVec4 | UVec2 | UVec3 | UVec4 | Vec2 | Vec3 | Vec4 | Mat3 | Mat4 | Quat;

class CompositePrimitiveType<T extends VecValue> extends PrimitiveType<T> {
    private readonly alignments: { tight: number; std140: number; std430: number };

    constructor(label: string, size: number, alignments: {
        tight: number;
        std140: number;
        std430: number
    }, ops: PrimitiveOps<T>, options?: { defaultValue?: T; description?: string }) {
        super(label, size, ops, options);
        this.alignments = alignments;
    }

    getBaseAlignment(mode: AlignmentMode): number {
        return this.alignments[mode];
    }
}

// New vector/matrix composite primitive builders (instances only)

export function uvec2(options?: { defaultValue?: UVec2; description?: string }): CompositePrimitiveType<UVec2> {
    return new CompositePrimitiveType<UVec2>('uvec2', 8, {tight: 8, std140: 8, std430: 8}, {
        read: (view: DataView, offset: number, target?: UVec2) => {
            const x = view.getUint32(offset, true);
            const y = view.getUint32(offset + 4, true);
            const inst = target ?? new UVec2();
            inst.x = x;
            inst.y = y;
            return inst;
        },
        write: (view: DataView, offset: number, value: UVec2) => {
            view.setUint32(offset, value.x, true);
            view.setUint32(offset + 4, value.y, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function uvec3(options?: { defaultValue?: UVec3; description?: string }): CompositePrimitiveType<UVec3> {
    return new CompositePrimitiveType<UVec3>('uvec3', 12, {tight: 12, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: UVec3) => {
            const x = view.getUint32(offset, true);
            const y = view.getUint32(offset + 4, true);
            const z = view.getUint32(offset + 8, true);
            const inst = target ?? new UVec3();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            return inst;
        },
        write: (view: DataView, offset: number, value: UVec3) => {
            view.setUint32(offset, value.x, true);
            view.setUint32(offset + 4, value.y, true);
            view.setUint32(offset + 8, value.z, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function uvec4(options?: { defaultValue?: UVec4; description?: string }): CompositePrimitiveType<UVec4> {
    return new CompositePrimitiveType<UVec4>('uvec4', 16, {tight: 16, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: UVec4) => {
            const x = view.getUint32(offset, true);
            const y = view.getUint32(offset + 4, true);
            const z = view.getUint32(offset + 8, true);
            const w = view.getUint32(offset + 12, true);
            const inst = target ?? new UVec4();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            inst.w = w;
            return inst;
        },
        write: (view: DataView, offset: number, value: UVec4) => {
            view.setUint32(offset, value.x, true);
            view.setUint32(offset + 4, value.y, true);
            view.setUint32(offset + 8, value.z, true);
            view.setUint32(offset + 12, value.w, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function ivec2(options?: { defaultValue?: IVec2; description?: string }): CompositePrimitiveType<IVec2> {
    return new CompositePrimitiveType<IVec2>('ivec2', 8, {tight: 8, std140: 8, std430: 8}, {
        read: (view: DataView, offset: number, target?: IVec2) => {
            const x = view.getInt32(offset, true);
            const y = view.getInt32(offset + 4, true);
            const inst = target ?? new IVec2();
            inst.x = x;
            inst.y = y;
            return inst;
        },
        write: (view: DataView, offset: number, value: IVec2) => {
            view.setInt32(offset, value.x, true);
            view.setInt32(offset + 4, value.y, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function ivec3(options?: { defaultValue?: IVec3; description?: string }): CompositePrimitiveType<IVec3> {
    return new CompositePrimitiveType<IVec3>('ivec3', 12, {tight: 12, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: IVec3) => {
            const x = view.getInt32(offset, true);
            const y = view.getInt32(offset + 4, true);
            const z = view.getInt32(offset + 8, true);
            const inst = target ?? new IVec3();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            return inst;
        },
        write: (view: DataView, offset: number, value: IVec3) => {
            view.setInt32(offset, value.x, true);
            view.setInt32(offset + 4, value.y, true);
            view.setInt32(offset + 8, value.z, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function ivec4(options?: { defaultValue?: IVec4; description?: string }): CompositePrimitiveType<IVec4> {
    return new CompositePrimitiveType<IVec4>('ivec4', 16, {tight: 16, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: IVec4) => {
            const x = view.getInt32(offset, true);
            const y = view.getInt32(offset + 4, true);
            const z = view.getInt32(offset + 8, true);
            const w = view.getInt32(offset + 12, true);
            const inst = target ?? new IVec4();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            inst.w = w;
            return inst;
        },
        write: (view: DataView, offset: number, value: IVec4) => {
            view.setInt32(offset, value.x, true);
            view.setInt32(offset + 4, value.y, true);
            view.setInt32(offset + 8, value.z, true);
            view.setInt32(offset + 12, value.w, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function vec2(options?: { defaultValue?: Vec2; description?: string }): CompositePrimitiveType<Vec2> {
    return new CompositePrimitiveType<Vec2>('vec2', 8, {tight: 8, std140: 8, std430: 8}, {
        read: (view: DataView, offset: number, target?: Vec2) => {
            const x = view.getFloat32(offset, true);
            const y = view.getFloat32(offset + 4, true);
            const inst = target ?? new Vec2();
            inst.x = x;
            inst.y = y;
            return inst;
        },
        write: (view: DataView, offset: number, value: Vec2) => {
            view.setFloat32(offset, value.x, true);
            view.setFloat32(offset + 4, value.y, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function vec3(options?: { defaultValue?: Vec3; description?: string }): CompositePrimitiveType<Vec3> {
    return new CompositePrimitiveType<Vec3>('vec3', 12, {tight: 12, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: Vec3) => {
            const x = view.getFloat32(offset, true);
            const y = view.getFloat32(offset + 4, true);
            const z = view.getFloat32(offset + 8, true);
            const inst = target ?? new Vec3();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            return inst;
        },
        write: (view: DataView, offset: number, value: Vec3) => {
            view.setFloat32(offset, value.x, true);
            view.setFloat32(offset + 4, value.y, true);
            view.setFloat32(offset + 8, value.z, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function vec4(options?: { defaultValue?: Vec4; description?: string }): CompositePrimitiveType<Vec4> {
    return new CompositePrimitiveType<Vec4>('vec4', 16, {tight: 16, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: Vec4) => {
            const x = view.getFloat32(offset, true);
            const y = view.getFloat32(offset + 4, true);
            const z = view.getFloat32(offset + 8, true);
            const w = view.getFloat32(offset + 12, true);
            const inst = target ?? new Vec4();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            inst.w = w;
            return inst;
        },
        write: (view: DataView, offset: number, value: Vec4) => {
            view.setFloat32(offset, value.x, true);
            view.setFloat32(offset + 4, value.y, true);
            view.setFloat32(offset + 8, value.z, true);
            view.setFloat32(offset + 12, value.w, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function quat(options?: { defaultValue?: Quat; description?: string }): CompositePrimitiveType<Quat> {
    return new CompositePrimitiveType<Quat>('quat', 16, {tight: 16, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: Quat) => {
            const x = view.getFloat32(offset, true);
            const y = view.getFloat32(offset + 4, true);
            const z = view.getFloat32(offset + 8, true);
            const w = view.getFloat32(offset + 12, true);
            const inst = target ?? new Quat();
            inst.x = x;
            inst.y = y;
            inst.z = z;
            inst.w = w;
            return inst;
        },
        write: (view: DataView, offset: number, value: Quat) => {
            view.setFloat32(offset, value.x, true);
            view.setFloat32(offset + 4, value.y, true);
            view.setFloat32(offset + 8, value.z, true);
            view.setFloat32(offset + 12, value.w, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function mat3(options?: { defaultValue?: Mat3; description?: string }): CompositePrimitiveType<Mat3> {
    return new CompositePrimitiveType<Mat3>('mat3', 48, {tight: 16, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: Mat3) => {
            // Sequential read of 9 floats (assumes provided flat array order matches engine representation now set to column-major externally).
            const tmp: number[] = new Array(9);
            for (let i = 0; i < 9; i++) tmp[i] = view.getFloat32(offset + i * 4, true);
            const inst = target ?? new Mat3();
            inst.set(tmp);
            return inst;
        },
        write: (view: DataView, offset: number, value: Mat3) => {
            const arr = value.toArray();
            for (let i = 0; i < 9; i++) view.setFloat32(offset + i * 4, arr[i]!, true);
            // Remaining 12 bytes (padding) left untouched.
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

export function mat4(options?: { defaultValue?: Mat4; description?: string }): CompositePrimitiveType<Mat4> {
    return new CompositePrimitiveType<Mat4>('mat4', 64, {tight: 16, std140: 16, std430: 16}, {
        read: (view: DataView, offset: number, target?: Mat4) => {
            // Sequential read of 16 floats.
            const tmp: number[] = new Array(16);
            for (let i = 0; i < 16; i++) tmp[i] = view.getFloat32(offset + i * 4, true);
            const inst = target ?? new Mat4();
            inst.set(tmp);
            return inst;
        },
        write: (view: DataView, offset: number, value: Mat4) => {
            const arr = value.toArray();
            for (let i = 0; i < 16; i++) view.setFloat32(offset + i * 4, arr[i]!, true);
        }
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

// Internal helpers
function primitiveFloat(label: string, TA: NumericTypedArrayConstructor, size: number, options?: {
    defaultValue?: number;
    description?: string
}): PrimitiveType<number> {
    return new PrimitiveType<number>(label, size, {
        read: (view: DataView, offset: number) => size === 4 ? view.getFloat32(offset, true) : view.getFloat64(offset, true),
        write: (view: DataView, offset: number, value: number) => size === 4 ? view.setFloat32(offset, value, true) : view.setFloat64(offset, value, true),
        createTypedArray: (buffer: ArrayBuffer, offset: number, length: number) => new TA(buffer, offset, length),
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

function primitiveInt(label: string, TA: NumericTypedArrayConstructor, size: number, signed: boolean, options?: {
    defaultValue?: number;
    description?: string
}): PrimitiveType<number> {
    return new PrimitiveType<number>(label, size, {
        read: (view: DataView, offset: number) => signed ? (size === 4 ? view.getInt32(offset, true) : view.getInt8(offset)) : (size === 4 ? view.getUint32(offset, true) : view.getUint8(offset)),
        write: (view: DataView, offset: number, value: number) => signed ? (size === 4 ? view.setInt32(offset, value, true) : view.setInt8(offset, value)) : (size === 4 ? view.setUint32(offset, value, true) : view.setUint8(offset, value)),
        createTypedArray: (buffer: ArrayBuffer, offset: number, length: number) => new TA(buffer, offset, length),
    }, {defaultValue: options?.defaultValue, description: options?.description});
}

function roundUp(v: number, a: number): number {
    return Math.ceil(v / a) * a;
}

function effectiveSize(schema: Schema, mode: AlignmentMode): number {
    if (schema instanceof PrimitiveType || schema instanceof CompositePrimitiveType) {
        return schema.size;
    } else if (schema instanceof StructSchema) {
        const temp = new StructSchema(schema.fields, {alignment: mode});
        return temp.size;
    } else if (schema instanceof ArraySchema) {
        const elemAlign = schema.element.getBaseAlignment(mode);
        const elemSize = effectiveSize(schema.element, mode);
        let stride: number;
        if (mode === 'tight') stride = elemSize;
        else if (mode === 'std140') stride = roundUp(elemSize, 16);
        else stride = roundUp(elemSize, elemAlign); // std430
        return stride * schema.length;
    } else {
        return (schema as BaseSchema).size;
    }
}

// Helper to construct vector/matrix holder instances
function makeHolder(label: string): VecValue {
    switch (label) {
        case 'vec2':
            return new Vec2();
        case 'vec3':
            return new Vec3();
        case 'vec4':
            return new Vec4();
        case 'uvec2':
            return new UVec2();
        case 'uvec3':
            return new UVec3();
        case 'uvec4':
            return new UVec4();
        case 'ivec2':
            return new IVec2();
        case 'ivec3':
            return new IVec3();
        case 'ivec4':
            return new IVec4();
        case 'quat':
            return new Quat();
        case 'mat3':
            return new Mat3();
        case 'mat4':
            return new Mat4();
        default:
            throw new Error(`Unsupported composite primitive label '${label}'`);
    }
}

// Strongly typed accessor definition
function defineAccessor<S extends Schema>(target: Record<string, unknown>, key: string, schema: S, buffer: ArrayBuffer, view: DataView, fieldOffset: number, mode?: AlignmentMode) {
    if (schema instanceof CompositePrimitiveType) {
        type TComp = typeof schema extends CompositePrimitiveType<infer C> ? C : never;
        let holder = makeHolder(schema.label) as TComp;
        Object.defineProperty(target, key, {
            get: () => {
                holder = schema.ops.read(view, fieldOffset, holder as TComp) as TComp;
                return holder;
            },
            set: (v: TComp) => schema.ops.write(view, fieldOffset, v),
            enumerable: true,
        });
        return;
    }
    if (schema instanceof PrimitiveType) {
        type TPrim = typeof schema extends PrimitiveType<infer P> ? P : never;
        Object.defineProperty(target, key, {
            get: () => schema.ops.read(view, fieldOffset) as TPrim,
            set: (v: TPrim) => schema.ops.write(view, fieldOffset, v as number),
            enumerable: true,
        });
    } else if (schema instanceof ArraySchema) {
        const arrSchema = schema.element;
        const length = schema.length;
        const arrBase = fieldOffset;
        const arrMode: AlignmentMode = mode ?? schema.alignment ?? 'std140';
        const elemAlign = arrSchema.getBaseAlignment(arrMode);
        const elemEffSize = effectiveSize(arrSchema, arrMode);
        const runtimeStride = (arrMode === 'tight') ? elemEffSize : (arrMode === 'std140') ? roundUp(elemEffSize, 16) : roundUp(elemEffSize, elemAlign);
        if (arrSchema instanceof PrimitiveType && arrSchema.ops.createTypedArray && runtimeStride === arrSchema.size) {
            const ta = arrSchema.ops.createTypedArray(buffer, arrBase, length);
            Object.defineProperty(target, key, {value: ta, enumerable: true, writable: false});
        } else {
            // Build generic array-like object
            const arrObj = {length} as ArrayInstance<typeof arrSchema> & Record<string, unknown>;
            for (let i = 0; i < length; i++) {
                const elemOffset = arrBase + i * runtimeStride;
                if (arrSchema instanceof CompositePrimitiveType) {
                    type TArrComp = typeof arrSchema extends CompositePrimitiveType<infer VC> ? VC : never;
                    let elemHolder = makeHolder(arrSchema.label) as TArrComp;
                    Object.defineProperty(arrObj, i.toString(), {
                        get: () => {
                            elemHolder = arrSchema.ops.read(view, elemOffset, elemHolder as TArrComp) as TArrComp;
                            return elemHolder;
                        },
                        set: (v: TArrComp) => arrSchema.ops.write(view, elemOffset, v),
                        enumerable: true,
                    });
                } else if (arrSchema instanceof PrimitiveType) {
                    type TArrPrim = typeof arrSchema extends PrimitiveType<infer VP> ? VP : never;
                    Object.defineProperty(arrObj, i.toString(), {
                        get: () => arrSchema.ops.read(view, elemOffset) as TArrPrim,
                        set: (v: TArrPrim) => arrSchema.ops.write(view, elemOffset, v),
                        enumerable: true,
                    });
                } else if (arrSchema instanceof StructSchema) {
                    const nestedOptions: StructOptions<FieldMap> = arrSchema.defaults ? {
                        alignment: arrMode,
                        defaults: arrSchema.defaults
                    } : {alignment: arrMode};
                    const nested = new StructSchema(arrSchema.fields, nestedOptions)
                        .create(buffer, elemOffset, {initializeDefaults: true});
                    Object.defineProperty(arrObj, i.toString(), {value: nested, enumerable: true, writable: false});
                } else {
                    throw new Error('Unsupported array element schema');
                }
            }
            Object.defineProperty(target, key, {value: arrObj, enumerable: true, writable: false});
        }
    } else if (schema instanceof StructSchema) {
        const structAlignment = mode ?? schema.alignmentMode;
        const nestedOptions: StructOptions<FieldMap> = schema.defaults ? {
            alignment: structAlignment,
            defaults: schema.defaults
        } : {alignment: structAlignment};
        const nested = new StructSchema(schema.fields, nestedOptions)
            .create(buffer, fieldOffset, {initializeDefaults: true});
        Object.defineProperty(target, key, {value: nested, enumerable: true, writable: false});
    } else {
        throw new Error('Unsupported schema kind');
    }
}

function applyDefaults<F extends FieldMap>(desc: StructSchema<F>, instance: StructInstance<InferObject<F>>) {
    for (const key of desc.order) {
        const schema = desc.fields[key]!;
        const valueDefaults = desc.defaults?.[key as string];
        if (schema instanceof PrimitiveType) {
            const def = (valueDefaults !== undefined ? valueDefaults : schema.defaultValue) as Infer<typeof schema> | undefined;
            if (def !== undefined) (instance as unknown as Record<string, unknown>)[key as string] = def as unknown as never;
        } else if (schema instanceof ArraySchema) {
            const elementSchema = schema.element; // local alias to preserve narrowed type info
            const arr = (instance as unknown as Record<string, unknown>)[key as string] as ArrayInstance<typeof elementSchema>;
            const defSource = (valueDefaults as unknown) ?? schema.defaultValue;
            if (defSource !== undefined) {
                if (typeof defSource === 'function') {
                    const elementValue = (defSource as () => Infer<typeof elementSchema>)();
                    for (let i = 0; i < schema.length; i++) assignArrayElement(elementSchema, arr, i, elementValue);
                } else if (Array.isArray(defSource)) {
                    for (let i = 0; i < schema.length && i < defSource.length; i++) assignArrayElement(elementSchema, arr, i, defSource[i] as Infer<typeof elementSchema>);
                } else { // single value repeat
                    for (let i = 0; i < schema.length; i++) assignArrayElement(elementSchema, arr, i, defSource as Infer<typeof elementSchema>);
                }
            } else if (elementSchema instanceof PrimitiveType && elementSchema.defaultValue !== undefined) {
                for (let i = 0; i < schema.length; i++) assignArrayElement(elementSchema, arr, i, elementSchema.defaultValue as Infer<typeof elementSchema>);
            }
        } else if (schema instanceof StructSchema) {
            if (valueDefaults && typeof valueDefaults === 'object') {
                // recursively assign
                applyNestedDefaults(schema as StructSchema<FieldMap>, (instance as unknown as Record<string, unknown>)[key as string] as StructInstance<InferObject<FieldMap>>, valueDefaults as Partial<Record<string, unknown>>);
            }
        }
    }
}

function assignArrayElement<S extends Schema>(elementSchema: S, arrObj: ArrayInstance<S>, index: number, value: Infer<S>) {
    if (elementSchema instanceof PrimitiveType) {
        (arrObj as unknown as { [n: number]: Infer<S> })[index] = value;
    } else if (elementSchema instanceof StructSchema) {
        applyNestedDefaults(elementSchema as StructSchema<FieldMap>, (arrObj as unknown as {
            [n: number]: unknown
        })[index] as StructInstance<InferObject<FieldMap>>, value as unknown as Partial<Record<string, unknown>>);
    }
}

function applyNestedDefaults<F extends FieldMap>(schema: StructSchema<F>, target: StructInstance<InferObject<F>>, defaults: Partial<{ [K in keyof F]: unknown }>) {
    const keys = Object.keys(defaults) as (keyof F)[];
    for (const k of keys) {
        const fieldSchema = schema.fields[k];
        if (!fieldSchema) continue;
        const v = defaults[k];
        if (fieldSchema instanceof PrimitiveType) {
            (target as unknown as Record<string, unknown>)[k as string] = v as unknown as never;
        } else if (fieldSchema instanceof ArraySchema) {
            if (Array.isArray(v)) {
                const arr = (target as unknown as Record<string, unknown>)[k as string] as ArrayInstance<typeof fieldSchema.element>;
                for (let i = 0; i < fieldSchema.length && i < v.length; i++) assignArrayElement(fieldSchema.element, arr, i, v[i] as Infer<typeof fieldSchema.element>);
            }
        } else if (fieldSchema instanceof StructSchema) {
            applyNestedDefaults(fieldSchema as StructSchema<FieldMap>, (target as unknown as Record<string, unknown>)[k as string] as StructInstance<InferObject<FieldMap>>, v as Partial<Record<string, unknown>>);
        }
    }
}

// Backward compatible type alias
export type StructDesc<F extends FieldMap> = StructSchema<F>;

/**
 * Helper: construct a struct schema from a VertexBufferLayout definition.
 * Supports Float, Float2, Float3 element types.
 */
export function vertexBufferStruct(layout: VertexBufferLayout, _vertexCount?: number): StructSchema<FieldMap> {
    const fieldDefs: Record<string, Schema> = {};
    for (const el of layout.elements) {
        switch (el.type) {
            case VertexElementDataType.Float:
                fieldDefs[el.name] = f32();
                break;
            case VertexElementDataType.Float2:
                fieldDefs[el.name] = vec2();
                break;
            case VertexElementDataType.Float3:
                fieldDefs[el.name] = vec3();
                break;
            default:
                throw new Error(`vertexBufferStruct: Unsupported element type for field '${el.name}'`);
        }
    }
    return struct(fieldDefs);
}

// ==========================
// JSON Serialization/Deserialization
// ==========================

/**
 * JSON representation of a schema for serialization
 */
interface SchemaJSONPrimitive {
    kind: 'primitive';
    label: string;
    // size: number;
    defaultValue?: unknown;
    description?: string;
}

interface SchemaJSONComposite {
    kind: 'composite';
    label: string;
    // size: number;
    defaultValue?: unknown;
    description?: string;
}

interface SchemaJSONArray {
    kind: 'array';
    length: number;
    alignment?: AlignmentMode;
    element: SchemaJSON;
    defaults?: Record<string, unknown>;
    description?: string;
}

interface SchemaJSONStruct {
    kind: 'struct';
    fields: Record<string, SchemaJSON>;
    alignment?: AlignmentMode;
    defaults?: Record<string, unknown>;
    description?: string;
}

type SchemaJSON = SchemaJSONPrimitive | SchemaJSONComposite | SchemaJSONArray | SchemaJSONStruct;

// interface SchemaJSON {
//     kind: 'primitive' | 'composite' | 'array' | 'struct';
//     label?: string;
//     // size?: number;
//     length?: number;
//     element?: SchemaJSON;
//     fields?: Record<string, SchemaJSON>;
//     alignment?: AlignmentMode;
//     defaultValue?: unknown;
//     defaults?: Record<string, unknown>;
//     description?: string;
// }

/**
 * Serialize a schema to a JSON-compatible object
 */
export function schemaToJSON(schema: Schema | StructSchema<any> | ArraySchema<any>): SchemaJSON {
    if (schema instanceof CompositePrimitiveType) {
        const json: SchemaJSON = {
            kind: 'composite',
            label: schema.label,
            // size: schema.size,
            description: schema.description,
        };
        if (schema.defaultValue !== undefined) {
            // Serialize vector/matrix default values
            const def = schema.defaultValue as VecValue;
            if (def instanceof Vec2 || def instanceof Vec3 || def instanceof Vec4) {
                json.defaultValue = {x: def.x, y: def.y, z: (def as Vec3).z, w: (def as Vec4).w};
            } else if (def instanceof Mat3 || def instanceof Mat4) {
                json.defaultValue = def.toArray();
            }
        }
        return json;
    }

    if (schema instanceof PrimitiveType) {
        const json: SchemaJSON = {
            kind: 'primitive',
            label: schema.label,
            // size: schema.size,
            description: schema.description,
        };
        if (schema.defaultValue !== undefined) {
            json.defaultValue = schema.defaultValue;
        }
        return json;
    }

    if (schema instanceof ArraySchema) {
        const json: SchemaJSON = {
            kind: 'array',
            length: schema.length,
            alignment: schema.alignment,
            element: schemaToJSON(schema.element),
            description: schema.description,
        };
        if (schema.defaultValue !== undefined) {
            // Handle different default value types
            const defVals = schema.defaultValue;
            if (typeof defVals === 'function') {
                // Cannot serialize functions, skip (functions are not JSON-serializable)
            } else if (Array.isArray(defVals)) {
                json.defaults = {array: serializeDefaultValues(defVals)};
            } else {
                json.defaults = {single: serializeDefaultValue(defVals)};
            }
        }
        return json;
    }

    if (schema instanceof StructSchema) {
        const fieldsJSON: Record<string, SchemaJSON> = {};
        for (const key of schema.order) {
            fieldsJSON[key as string] = schemaToJSON(schema.fields[key]!);
        }
        const json: SchemaJSON = {
            kind: 'struct',
            fields: fieldsJSON,
            alignment: schema.alignmentMode,
            description: schema.description,
        };
        if (schema.defaults) {
            json.defaults = serializeDefaults(schema.defaults);
        }
        return json;
    }

    throw new Error('Unknown schema type');
}

/**
 * Helper to serialize a single default value
 */
function serializeDefaultValue(value: unknown): unknown {
    if (value instanceof Vec2 || value instanceof Vec3 || value instanceof Vec4) {
        return {x: value.x, y: value.y, z: (value as Vec3).z, w: (value as Vec4).w};
    }
    if (value instanceof Mat3 || value instanceof Mat4) {
        return value.toArray();
    }
    if (typeof value === 'object' && value !== null) {
        // Recursively serialize object defaults
        const result: Record<string, unknown> = {};
        for (const [k, v] of Object.entries(value)) {
            result[k] = serializeDefaultValue(v);
        }
        return result;
    }
    return value;
}

/**
 * Helper to serialize an array of default values
 */
function serializeDefaultValues(values: unknown[]): unknown[] {
    return values.map(v => serializeDefaultValue(v));
}

/**
 * Helper to serialize struct defaults
 */
function serializeDefaults(defaults: Record<string, unknown>): Record<string, unknown> {
    const result: Record<string, unknown> = {};
    for (const [key, value] of Object.entries(defaults)) {
        result[key] = serializeDefaultValue(value);
    }
    return result;
}

/**
 * Deserialize a default value based on schema type
 */
function deserializeDefaultValue(value: unknown, label?: string): unknown {
    if (value === null || value === undefined) return value;

    if (typeof value === 'object' && !Array.isArray(value)) {
        const obj = value as Record<string, unknown>;
        // Check if it's a vector/matrix representation
        if (label === 'vec2' && 'x' in obj && 'y' in obj) {
            return new Vec2(obj.x as number, obj.y as number);
        }
        if (label === 'vec3' && 'x' in obj && 'y' in obj && 'z' in obj) {
            return new Vec3(obj.x as number, obj.y as number, obj.z as number);
        }
        if (label === 'vec4' && 'x' in obj && 'y' in obj && 'z' in obj && 'w' in obj) {
            return new Vec4(obj.x as number, obj.y as number, obj.z as number, obj.w as number);
        }
        // Recursively deserialize nested objects
        const result: Record<string, unknown> = {};
        for (const [k, v] of Object.entries(obj)) {
            result[k] = deserializeDefaultValue(v);
        }
        return result;
    }

    if (Array.isArray(value)) {
        if (label === 'mat3' && value.length === 9) {
            return new Mat3().set(value as number[]);
        }
        if (label === 'mat4' && value.length === 16) {
            return new Mat4().set(value as number[]);
        }
        return value.map(v => deserializeDefaultValue(v));
    }

    return value;
}

/**
 * Deserialize a schema from a JSON object
 */
export function schemaFromJSON(json: SchemaJSON): Schema {
    if (json.kind === 'primitive') {
        const def = json.defaultValue;
        switch (json.label) {
            case 'f32':
                return f32({defaultValue: def as number | undefined, description: json.description});
            case 'f64':
                return f64({defaultValue: def as number | undefined, description: json.description});
            case 'i32':
                return i32({defaultValue: def as number | undefined, description: json.description});
            case 'u32':
                return u32({defaultValue: def as number | undefined, description: json.description});
            case 'i8':
                return i8({defaultValue: def as number | undefined, description: json.description});
            case 'u8':
                return u8({defaultValue: def as number | undefined, description: json.description});
            case 'bool':
                return bool({defaultValue: def as boolean | undefined, description: json.description});
            default:
                throw new Error(`Unknown primitive label: ${json.label}`);
        }
    }

    if (json.kind === 'composite') {
        const def = deserializeDefaultValue(json.defaultValue, json.label) as VecValue | undefined;
        switch (json.label) {
            case 'vec2':
                return vec2({defaultValue: def as Vec2 | undefined, description: json.description});
            case 'vec3':
                return vec3({defaultValue: def as Vec3 | undefined, description: json.description});
            case 'vec4':
                return vec4({defaultValue: def as Vec4 | undefined, description: json.description});
            case 'mat3':
                return mat3({defaultValue: def as Mat3 | undefined, description: json.description});
            case 'mat4':
                return mat4({defaultValue: def as Mat4 | undefined, description: json.description});
            default:
                throw new Error(`Unknown composite label: ${json.label}`);
        }
    }

    if (json.kind === 'array') {
        if (!json.element || !json.length) {
            throw new Error('Array schema must have element and length');
        }
        const elementSchema = schemaFromJSON(json.element);
        const mode = json.alignment ?? 'std140';
        let defaultValues: unknown;

        if (json.defaults) {
            const defs = json.defaults as Record<string, unknown>;
            if ('array' in defs) {
                defaultValues = (defs.array as unknown[]).map(v =>
                    deserializeDefaultValue(v, (json.element as SchemaJSONPrimitive | SchemaJSONComposite).label)
                );
            } else if ('single' in defs) {
                defaultValues = deserializeDefaultValue(defs.single, (json.element as SchemaJSONPrimitive | SchemaJSONComposite).label);
            }
        }

        return arrayOf(elementSchema, json.length, {
            defaultValue: defaultValues as any,
            alignment: mode,
            description: json.description
        });
    }

    if (json.kind === 'struct') {
        if (!json.fields) {
            throw new Error('Struct schema must have fields');
        }
        const fields: FieldMap = {};
        for (const [key, fieldJSON] of Object.entries(json.fields)) {
            fields[key] = schemaFromJSON(fieldJSON);
        }

        const options: StructOptions<FieldMap> = {
            alignment: json.alignment ?? 'std140',
            description: json.description,
        };

        if (json.defaults) {
            options.defaults = deserializeDefaults(json.defaults, json.fields);
        }

        return struct(fields, options);
    }

    throw new Error(`Unknown schema kind: ${(json as any).kind}`);
}

/**
 * Helper to deserialize struct defaults
 */
function deserializeDefaults(
    defaults: Record<string, unknown>,
    fieldsJSON: Record<string, SchemaJSON>
): Record<string, unknown> {
    const result: Record<string, unknown> = {};
    for (const [key, value] of Object.entries(defaults)) {
        const fieldJSON = fieldsJSON[key];
        result[key] = deserializeDefaultValue(value, (fieldJSON as SchemaJSONPrimitive | SchemaJSONComposite)?.label);
    }
    return result;
}

/**
 * Serialize a StructSchema to a JSON string
 */
export function structToJSON<F extends FieldMap>(schema: StructSchema<F>): string {
    return JSON.stringify(schemaToJSON(schema), null, 2);
}

/**
 * Deserialize a StructSchema from a JSON string
 */
export function structFromJSON(json: string): StructSchema<FieldMap> {
    const parsed = JSON.parse(json) as SchemaJSON;
    const schema = schemaFromJSON(parsed);
    if (!(schema instanceof StructSchema)) {
        throw new Error('JSON does not represent a struct schema');
    }
    return schema;
}

/**
 * Serialize any schema (struct, array, or primitive) to JSON string
 */
export function schemaToJSONString(schema: Schema): string {
    return JSON.stringify(schemaToJSON(schema), null, 2);
}

/**
 * Deserialize any schema from JSON string
 */
export function schemaFromJSONString(json: string): Schema {
    const parsed = JSON.parse(json) as SchemaJSON;
    return schemaFromJSON(parsed);
}

