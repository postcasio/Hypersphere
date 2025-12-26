export class Box {
    // Minimum and maximum corners (inclusive). Use engine Vec3 type.
    min: Vec3;
    max: Vec3;

    /** Construct an empty box or from provided min/max. */
    constructor(min?: Vec3, max?: Vec3) {
        if (min && max) {
            this.min = new Vec3(min);
            this.max = new Vec3(max);
        } else {
            // Empty box by default
            this.min = new Vec3(Number.POSITIVE_INFINITY, Number.POSITIVE_INFINITY, Number.POSITIVE_INFINITY);
            this.max = new Vec3(Number.NEGATIVE_INFINITY, Number.NEGATIVE_INFINITY, Number.NEGATIVE_INFINITY);
        }
    }

    /** Marks the box as empty. */
    makeEmpty(): Box {
        this.min.set(Number.POSITIVE_INFINITY, Number.POSITIVE_INFINITY, Number.POSITIVE_INFINITY);
        this.max.set(Number.NEGATIVE_INFINITY, Number.NEGATIVE_INFINITY, Number.NEGATIVE_INFINITY);
        return this;
    }

    /** Returns true when the box is empty (no points). */
    isEmpty(): boolean {
        return this.max.x < this.min.x || this.max.y < this.min.y || this.max.z < this.min.z;
    }

    /** Sets the box to given min/max. */
    set(min: Vec3, max: Vec3): Box {
        this.min.set(min);
        this.max.set(max);
        return this;
    }

    /** Sets the box from an array of points. If points empty, becomes empty. */
    setFromPoints(points: Vec3[]): Box {
        this.makeEmpty();
        for (let i = 0; i < points.length; i++) {
            this.expandByPoint(points[i]!);
        }
        return this;
    }

    /** Expands the box to include the given point. */
    expandByPoint(p: Vec3): Box {
        if (this.isEmpty()) {
            this.min.set(p);
            this.max.set(p);
            return this;
        }
        if (p.x < this.min.x) this.min.x = p.x;
        if (p.y < this.min.y) this.min.y = p.y;
        if (p.z < this.min.z) this.min.z = p.z;
        if (p.x > this.max.x) this.max.x = p.x;
        if (p.y > this.max.y) this.max.y = p.y;
        if (p.z > this.max.z) this.max.z = p.z;
        return this;
    }

    /** Expands the box in all directions by scalar amount (in-place). */
    expandByScalar(s: number): Box {
        if (this.isEmpty()) return this;
        this.min.x -= s; this.min.y -= s; this.min.z -= s;
        this.max.x += s; this.max.y += s; this.max.z += s;
        return this;
    }

    /** Returns true if the point lies inside or on the boundary of the box. */
    containsPoint(p: Vec3): boolean {
        if (this.isEmpty()) return false;
        return p.x >= this.min.x && p.x <= this.max.x &&
               p.y >= this.min.y && p.y <= this.max.y &&
               p.z >= this.min.z && p.z <= this.max.z;
    }

    /** Returns true if this box intersects another box (AABB intersection). */
    intersectsBox(other: Box): boolean {
        if (this.isEmpty() || other.isEmpty()) return false;
        return !(other.min.x > this.max.x || other.max.x < this.min.x ||
                 other.min.y > this.max.y || other.max.y < this.min.y ||
                 other.min.z > this.max.z || other.max.z < this.min.z);
    }

    /** Expands this box to include the union with another box (in-place). */
    union(other: Box): Box {
        if (other.isEmpty()) return this;
        if (this.isEmpty()) {
            this.min.set(other.min);
            this.max.set(other.max);
            return this;
        }
        if (other.min.x < this.min.x) this.min.x = other.min.x;
        if (other.min.y < this.min.y) this.min.y = other.min.y;
        if (other.min.z < this.min.z) this.min.z = other.min.z;
        if (other.max.x > this.max.x) this.max.x = other.max.x;
        if (other.max.y > this.max.y) this.max.y = other.max.y;
        if (other.max.z > this.max.z) this.max.z = other.max.z;
        return this;
    }

    /** Replaces this box with the intersection of itself and another box (in-place). */
    intersect(other: Box): Box {
        if (this.isEmpty() || other.isEmpty()) return this.makeEmpty();
        this.min.x = Math.max(this.min.x, other.min.x);
        this.min.y = Math.max(this.min.y, other.min.y);
        this.min.z = Math.max(this.min.z, other.min.z);
        this.max.x = Math.min(this.max.x, other.max.x);
        this.max.y = Math.min(this.max.y, other.max.y);
        this.max.z = Math.min(this.max.z, other.max.z);
        // If intersection is invalid, make empty
        if (this.isEmpty()) this.makeEmpty();
        return this;
    }

    /** Returns the center point of the box. If empty, returns a zero Vec3. */
    getCenter(out?: Vec3): Vec3 {
        if (!out) out = new Vec3();
        if (this.isEmpty()) {
            out.set(0);
            return out;
        }
        out.x = (this.min.x + this.max.x) * 0.5;
        out.y = (this.min.y + this.max.y) * 0.5;
        out.z = (this.min.z + this.max.z) * 0.5;
        return out;
    }

    /** Returns the size (width/height/depth) of the box. If empty, returns zero Vec3. */
    getSize(out?: Vec3): Vec3 {
        if (!out) out = new Vec3();
        if (this.isEmpty()) {
            out.set(0);
            return out;
        }
        out.x = this.max.x - this.min.x;
        out.y = this.max.y - this.min.y;
        out.z = this.max.z - this.min.z;
        return out;
    }

    /** Translates the box by the given offset (in-place). */
    translate(offset: Vec3): Box {
        if (this.isEmpty()) return this;
        this.min.x += offset.x; this.min.y += offset.y; this.min.z += offset.z;
        this.max.x += offset.x; this.max.y += offset.y; this.max.z += offset.z;
        return this;
    }

    /** Creates a new Box with the same min/max. */
    clone(): Box {
        if (this.isEmpty()) return new Box();
        return new Box(new Vec3(this.min), new Vec3(this.max));
    }

    /** Returns a readable string for debugging. */
    toString(): string {
        if (this.isEmpty()) return 'Box(Empty)';
        return `Box(min: {x:${this.min.x}, y:${this.min.y}, z:${this.min.z}}, max: {x:${this.max.x}, y:${this.max.y}, z:${this.max.z}})`;
    }
}