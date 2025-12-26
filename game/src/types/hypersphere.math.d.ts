declare type VectorComponentSource = number | Vec2 | Vec3 | Vec4 | IVec2 | IVec3 | IVec4 | UVec2 | UVec3 | UVec4;

/** Two-dimensional vector. Backed by engine object with x/y accessors. */
declare class Vec2 {
    /** Zero vector [0,0]. */
    static readonly ZERO: Vec2;
    /** One vector [1,1]. */
    static readonly ONE: Vec2;
    /** X component. */
    x: number;
    /** Y component. */
    y: number;
    /** Color aliases: r/g map to x/y. */
    r: number;
    g: number;
    /** Texture coordinate aliases: u/v map to x/y. */
    u: number;
    v: number;

    /**
     * Flexible constructor.
     * Usage rules:
     *  - No arguments: initializes to [0,0].
     *  - Single number: fills both components with that number.
     *  - Otherwise: any mix of numbers and Vec2/Vec3/Vec4 instances whose total provided components equals 2.
     *    Extra components in later vectors are ignored; fewer than 2 total components throws.
     */
    constructor(...args: VectorComponentSource[]);

    /** Returns [x, y]. */
    toArray(): [number, number];

    /**
     * Sets components from a flexible argument list.
     *  - set(n) fills both components with n.
     *  - set(...mix) aggregates numeric components from numbers / Vec2/3/4 instances until 2 components gathered.
     * Returns this.
     */
    set(...args: VectorComponentSource[]): Vec2;

    normalize(): Vec2;

    /** In-place addition. Adds scalar to each component or adds another Vec2 component-wise. Returns this. */
    add(v: number): Vec2;
    add(v: Vec2): Vec2;

    /** In-place subtraction. Subtracts scalar from each component or subtracts another Vec2 component-wise. Returns this. */
    subtract(v: number): Vec2;
    subtract(v: Vec2): Vec2;

    /** In-place multiplication. Multiplies each component by scalar or component-wise by another Vec2. Returns this. */
    multiply(v: number): Vec2;
    multiply(v: Vec2): Vec2;

    /** In-place division. Divides each component by scalar or component-wise by another Vec2. Returns this. */
    divide(v: number): Vec2;
    divide(v: Vec2): Vec2;

    dot(other: Vec2): number;
}

/** Three-dimensional vector. Backed by engine object with x/y/z accessors. */
declare class Vec3 {
    /** Zero vector [0,0,0]. */
    static readonly ZERO: Vec3;
    /** One vector [1,1,1]. */
    static readonly ONE: Vec3;
    /** Up vector [0,1,0]. */
    static readonly UP: Vec3;
    /** X-axis unit vector [1,0,0]. */
    static readonly X_AXIS: Vec3;
    /** Y-axis unit vector [0,1,0]. */
    static readonly Y_AXIS: Vec3;
    /** Z-axis unit vector [0,0,1]. */
    static readonly Z_AXIS: Vec3;
    x: number;
    y: number;
    z: number;
    r: number;
    g: number;
    b: number;

    /**
     * Flexible constructor.
     *  - No arguments: [0,0,0]
     *  - Single number: fills all components.
     *  - Otherwise: aggregate numbers and Vec2/Vec3/Vec4 instances until 3 components collected.
     */
    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number, number];

    /** Flexible setter (see constructor rules). Returns this. */
    set(...args: VectorComponentSource[]): Vec3;

    eulerAngles(quat: Quat): Vec3;

    normalize(): Vec3;

    /** In-place addition. Adds scalar to each component or adds another Vec3 component-wise. Returns this. */
    add(v: number): Vec3;
    add(v: Vec3): Vec3;

    /** In-place subtraction. Subtracts scalar from each component or subtracts another Vec3 component-wise. Returns this. */
    subtract(v: number): Vec3;
    subtract(v: Vec3): Vec3;

    /** In-place multiplication. Multiplies each component by scalar or component-wise by another Vec3. Returns this. */
    multiply(v: number): Vec3;
    multiply(v: Vec3): Vec3;

    /** In-place division. Divides each component by scalar (zero leaves component unchanged) or component-wise by another Vec3 (ignores zero divisors). Returns this. */
    divide(v: number): Vec3;
    divide(v: Vec3): Vec3;

    cross(other: Vec3): Vec3;

    dot(other: Vec3): number;
}

/** Four-dimensional vector. Backed by engine object with x/y/z/w accessors. */
declare class Vec4 {
    /** Zero vector [0,0,0,0]. */
    static readonly ZERO: Vec4;
    /** One vector [1,1,1,1]. */
    static readonly ONE: Vec4;
    x: number;
    y: number;
    z: number;
    w: number;
    r: number;
    g: number;
    b: number;
    a: number;

    /**
     * Flexible constructor.
     *  - No arguments: [0,0,0,0]
     *  - Single number: fills all 4 components.
     *  - Otherwise: aggregate numbers and Vec2/Vec3/Vec4 instances until 4 components collected.
     */
    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number, number, number];

    /** Flexible setter (see constructor rules). Returns this. */
    set(...args: VectorComponentSource[]): Vec4;

    normalize(): Vec4;

    /** In-place addition. Adds scalar to each component or adds another Vec4 component-wise. Returns this. */
    add(v: number): Vec4;
    add(v: Vec4): Vec4;

    /** In-place subtraction. Subtracts scalar from each component or subtracts another Vec4 component-wise. Returns this. */
    subtract(v: number): Vec4;
    subtract(v: Vec4): Vec4;

    /** In-place multiplication. Multiplies each component by scalar or component-wise by another Vec4. Returns this. */
    multiply(v: number): Vec4;
    multiply(v: Vec4): Vec4;

    /** In-place division. Divides each component by scalar or component-wise by another Vec4. Returns this. */
    divide(v: number): Vec4;
    divide(v: Vec4): Vec4;

    dot(other: Vec4): number;
}

/** 3x3 matrix. Backed by engine object. */
declare class Mat3 {
    /**
     * Creates a Mat3. Accepts an array-like of 9 numbers (row-major or engine-native order).
     */
    constructor();
    constructor(value: number); // fill all elements with a single number
    constructor(value: Mat3); // copy construct
    constructor(value: Mat4); // extract upper-left 3x3 from Mat4
    constructor(elements: number[] | ArrayLike<number>); // flat sequence of 9 numbers
    constructor(rows: [number, number, number][]); // array of 3 row tuples
    constructor(m00: number, m01: number, m02: number,
                m10: number, m11: number, m12: number,
                m20: number, m21: number, m22: number); // explicit element-wise

    /** Returns a flat array of 9 elements. */
    toArray(): number[];

    /** Flexible setter using the same patterns as the constructor. */
    set(): Mat3;
    set(value: number): Mat3;
    set(value: Mat3): Mat3;
    set(value: Mat4): Mat3;
    set(elements: number[] | ArrayLike<number>): Mat3;
    set(rows: [number, number, number][]): Mat3;
    set(m00: number, m01: number, m02: number,
        m10: number, m11: number, m12: number,
        m20: number, m21: number, m22: number): Mat3;
}

/** 4x4 matrix. Backed by engine object. */
declare class Mat4 {
    /**
     * Creates a Mat4. Accepts an array-like of 16 numbers (row-major or engine-native order).
     */
    constructor();
    constructor(value: number); // fill all elements with a single number
    constructor(value: Mat4); // copy construct
    constructor(value: Quat); // construct from rotation
    constructor(elements: number[] | ArrayLike<number>); // flat sequence of 16 numbers
    constructor(rows: [number, number, number, number][]); // array of 4 row tuples
    constructor(m00: number, m01: number, m02: number, m03: number,
                m10: number, m11: number, m12: number, m13: number,
                m20: number, m21: number, m22: number, m23: number,
                m30: number, m31: number, m32: number, m33: number);

    /** Flexible setter using the same patterns as the constructor. */
    set(): Mat4;
    set(value: number): Mat4;
    set(value: Mat4): Mat4;
    set(value: Quat): Mat4;
    set(elements: number[] | ArrayLike<number>): Mat4;
    set(rows: [number, number, number, number][]): Mat4;
    set(m00: number, m01: number, m02: number, m03: number,
        m10: number, m11: number, m12: number, m13: number,
        m20: number, m21: number, m22: number, m23: number,
        m30: number, m31: number, m32: number, m33: number): Mat4;

    /**
     * Transposes this matrix in place.
     * Returns this for chaining.
     */
    transpose(): Mat4;

    /**
     * Inverts this matrix in place.
     * Throws at runtime if the matrix is not invertible.
     * Returns this for chaining.
     */
    inverse(): Mat4;

    /**
     * Sets this matrix to a look-at transform.
     * @param eye Camera position.
     * @param center Target point to look at.
     * @param up Up vector (defaults to [0,1,0]).
     * @returns This matrix after setting the look-at transform.
     */
    lookAt(eye: Vec3, center: Vec3, up?: Vec3): Mat4;

    /**
     * Sets this matrix to a perspective projection.
     * @param fov Field of view in degrees.
     * @param aspectRatio Width/height aspect ratio.
     * @param near Near clip plane (> 0).
     * @param far Far clip plane (> near).
     * @returns This matrix after setting the perspective projection.
     */
    setPerspectiveProjection(fov: number, aspectRatio: number, near: number, far: number): Mat4;

    /**
     * Sets this matrix to an orthographic projection.
     * @param left Left plane X.
     * @param right Right plane X.
     * @param bottom Bottom plane Y.
     * @param top Top plane Y.
     * @param near Near clip plane.
     * @param far Far clip plane.
     * @returns This matrix after setting the orthographic projection.
     */
    setOrthographicProjection(left: number, right: number, bottom: number, top: number, near: number, far: number): Mat4;

    /**
     * Uniform or per-axis scale multiplication in place.
     * @param s Uniform scale (number) or per-axis scale (Vec3).
     * @returns This matrix after scaling (m = m * scaleMatrix).
     */
    scale(s: number): Mat4;
    scale(s: Vec3): Mat4;

    /**
     * Uniform or per-axis translation multiplication in place.
     * @param t Uniform translation applied to x,y,z if number; or per-axis translation if Vec3.
     * @returns This matrix after translation (m = m * translationMatrix).
     */
    translate(t: number): Mat4;
    translate(t: Vec3): Mat4;

    /**
     * In-place scalar or matrix multiplication.
     * multiply(s) scales all elements by scalar s.
     * multiply(m) post-multiplies by matrix m (this = this * m).
     */
    multiply(s: number): Mat4;
    multiply(m: Mat4): Mat4;

    /**
     * In-place scalar division (divides all elements by s). Division by zero throws at runtime.
     */
    divide(s: number): Mat4;

    /**
     * In-place addition.
     * add(s) adds scalar s to every element.
     * add(m) adds matrix m element-wise.
     */
    add(s: number): Mat4;
    add(m: Mat4): Mat4;

    /**
     * In-place subtraction.
     * subtract(s) subtracts scalar s from every element.
     * subtract(m) subtracts matrix m element-wise.
     */
    subtract(s: number): Mat4;
    subtract(m: Mat4): Mat4;

    /**
     * Sets this matrix to translation * rotation * scale composition.
     * Equivalent to translate(I, translation) * mat4_cast(rotation) * scale(I, scale).
     * Overwrites current matrix contents. Returns this for chaining.
     */
    setFromTranslationRotationScale(translation: Vec3, rotation: Quat, scale: Vec3): Mat4;

    /** Returns a flat array of 16 elements. */
    toArray(): number[];
}

/** Quaternion. Backed by engine object with x/y/z/w accessors. */
declare class Quat {
    /** X component. */
    x: number;
    /** Y component. */
    y: number;
    /** Z component. */
    z: number;
    /** W component. */
    w: number;

    constructor(...args: VectorComponentSource[]);
    constructor(quat: Quat);
    constructor(mat: Mat3);

    /** Returns [x, y, z, w]. */
    toArray(): [number, number, number, number];

    /** Sets this quaternion to represent a rotation of angle (in radians) around the given axis. Returns this. */
    angleAxis(angle: number, axis: Vec3): Quat;

    /** Post-multiplies this quaternion by another (this = this * q). Returns this. */
    multiply(q: Quat): Quat;

    /**
     * Sets this quaternion from Euler angles (radians), using the same convention
     * as Vec3.prototype.eulerAngles(quat). Returns this for chaining.
     */
    setFromEulerAngles(euler: Vec3): Quat;

    /** Flexible setter using the same patterns as the constructor. Returns this. */
    set(...args: VectorComponentSource): Quat;
    set(quat: Quat): Quat;
    set(mat3: Mat3): Quat;
}


/** Signed integer two-dimensional vector. Backed by engine object with x/y accessors. */
declare class IVec2 {
    static readonly ZERO: IVec2;
    static readonly ONE: IVec2;
    x: number;
    y: number;
    r: number;
    g: number;
    u: number;
    v: number;

    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number];

    set(...args: VectorComponentSource[]): IVec2;

    add(v: number): IVec2;
    add(v: IVec2): IVec2;

    subtract(v: number): IVec2;
    subtract(v: IVec2): IVec2;

    multiply(v: number): IVec2;
    multiply(v: IVec2): IVec2;

    divide(v: number): IVec2;
    divide(v: IVec2): IVec2;

    dot(other: IVec2): number;
}

/** Signed integer three-dimensional vector. */
declare class IVec3 {
    static readonly ZERO: IVec3;
    static readonly ONE: IVec3;
    x: number;
    y: number;
    z: number;
    r: number;
    g: number;
    b: number;

    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number, number];

    set(...args: VectorComponentSource[]): IVec3;

    add(v: number): IVec3;
    add(v: IVec3): IVec3;

    subtract(v: number): IVec3;
    subtract(v: IVec3): IVec3;

    multiply(v: number): IVec3;
    multiply(v: IVec3): IVec3;

    divide(v: number): IVec3;
    divide(v: IVec3): IVec3;

    dot(other: IVec3): number;
}

/** Signed integer four-dimensional vector. */
declare class IVec4 {
    static readonly ZERO: IVec4;
    static readonly ONE: IVec4;
    x: number;
    y: number;
    z: number;
    w: number;
    r: number;
    g: number;
    b: number;
    a: number;

    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number, number, number];

    set(...args: VectorComponentSource[]): IVec4;

    add(v: number): IVec4;
    add(v: IVec4): IVec4;

    subtract(v: number): IVec4;
    subtract(v: IVec4): IVec4;

    multiply(v: number): IVec4;
    multiply(v: IVec4): IVec4;

    divide(v: number): IVec4;
    divide(v: IVec4): IVec4;

    dot(other: IVec4): number;
}

declare class UVec2 {
    static readonly ZERO: UVec2;
    static readonly ONE: UVec2;
    x: number;
    y: number;
    r: number;
    g: number;
    u: number;
    v: number;

    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number];

    set(...args: VectorComponentSource[]): UVec2;

    add(v: number): UVec2;
    add(v: UVec2): UVec2;

    subtract(v: number): UVec2;
    subtract(v: UVec2): UVec2;

    multiply(v: number): UVec2;
    multiply(v: UVec2): UVec2;

    divide(v: number): UVec2;
    divide(v: UVec2): UVec2;

    dot(other: UVec2): number;
}

declare class UVec3 {
    static readonly ZERO: UVec3;
    static readonly ONE: UVec3;
    x: number;
    y: number;
    z: number;
    r: number;
    g: number;
    b: number;

    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number, number];

    set(...args: VectorComponentSource[]): UVec3;

    add(v: number): UVec3;
    add(v: UVec3): UVec3;

    subtract(v: number): UVec3;
    subtract(v: UVec3): UVec3;

    multiply(v: number): UVec3;
    multiply(v: UVec3): UVec3;

    divide(v: number): UVec3;
    divide(v: UVec3): UVec3;

    dot(other: UVec3): number;
}

declare class UVec4 {
    static readonly ZERO: UVec4;
    static readonly ONE: UVec4;
    x: number;
    y: number;
    z: number;
    w: number;
    r: number;
    g: number;
    b: number;
    a: number;

    constructor(...args: VectorComponentSource[]);

    toArray(): [number, number, number, number];

    set(...args: VectorComponentSource[]): UVec4;

    add(v: number): UVec4;
    add(v: UVec4): UVec4;

    subtract(v: number): UVec4;
    subtract(v: UVec4): UVec4;

    multiply(v: number): UVec4;
    multiply(v: UVec4): UVec4;

    divide(v: number): UVec4;
    divide(v: UVec4): UVec4;

    dot(other: UVec4): number;
}

