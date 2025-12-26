import type { StructInstance } from './StructDesc';

/**
 * Dynamic numeric Vector backed by a single contiguous ArrayBuffer.
 * Supports pushing 32-bit integers or 32-bit floats. Each element occupies 4 bytes.
 * Resizes using exponential growth (doubling) to minimize reallocations.
 */
export class Vector {
  private buffer: ArrayBuffer;
  private view: DataView;
  private _length: number = 0; // number of 32-bit elements stored
  private _capacity: number; // capacity in elements (not bytes)

  /**
   * Create a new Vector with an optional initial capacity (in elements).
   * If omitted or <= 0, a small default capacity is chosen.
   */
  constructor(initialCapacity: number = 0) {
    if (initialCapacity <= 0) initialCapacity = 8; // small default
    this._capacity = this.clampInitialCapacity(initialCapacity);
    this.buffer = new ArrayBuffer(this._capacity * 4);
    this.view = new DataView(this.buffer);
  }

  /** Current number of stored elements. */
  get length(): number { return this._length; }

  /** Current capacity (in elements) before a resize is needed. */
  get capacity(): number { return this._capacity; }

  /** Underlying ArrayBuffer (trimmed to current capacity, not length). */
  get arrayBuffer(): ArrayBuffer { return this.buffer; }

  /** Ensure internal capacity can fit at least minCapacity elements. */
  private ensureCapacity(minCapacity: number): void {
    if (minCapacity <= this._capacity) return;
    let newCap = this._capacity;
    // Exponential growth strategy: double until we cover minCapacity.
    while (newCap < minCapacity) {
      // Use 1.5x growth after large sizes to avoid huge jumps.
      if (newCap < 1024) {
        newCap *= 2;
      } else {
        newCap = Math.floor(newCap * 1.5);
      }
    }
    this.resizeBuffer(newCap);
  }

  /** Resize underlying buffer to exactly newCapacity (elements). */
  private resizeBuffer(newCapacity: number): void {
    const newBuffer = new ArrayBuffer(newCapacity * 4);
    // Copy existing bytes
    new Uint8Array(newBuffer).set(new Uint8Array(this.buffer, 0, this._length * 4));
    this.buffer = newBuffer;
    this.view = new DataView(this.buffer);
    this._capacity = newCapacity;
  }

  /** Clamp tiny initial capacities to avoid very frequent early resizes. */
  private clampInitialCapacity(c: number): number {
    if (c < 4) return 8;
    return c;
  }

  /** Push a 32-bit float value, resizing if necessary. */
  pushFloat(value: number): void {
    this.ensureCapacity(this._length + 1);
    this.view.setFloat32(this._length * 4, value, true); // little-endian
    this._length++;
  }

  /** Push a 32-bit integer value, resizing if necessary. */
  pushInt(value: number): void {
    this.ensureCapacity(this._length + 1);
    this.view.setInt32(this._length * 4, value | 0, true); // force int32
    this._length++;
  }

  /**
   * Append raw contents of another ArrayBuffer. Buffer size must be a multiple of 4 bytes.
   * Performs a single resize (if needed) then copies bytes.
   */
  pushArrayBuffer(src: ArrayBuffer): void {
    const bytes = src.byteLength;
    if (bytes === 0) return;
    if ((bytes & 3) !== 0) throw new Error('pushArrayBuffer: source byteLength must be a multiple of 4');
    const elements = bytes >>> 2; // divide by 4
    this.ensureCapacity(this._length + elements);
    new Uint8Array(this.buffer, this._length * 4, bytes).set(new Uint8Array(src));
    this._length += elements;
  }

  /**
   * Append the raw underlying buffer of a StructInstance (its "buffer" property).
   * Alias convenience over pushArrayBuffer.
   */
  pushStruct<T extends object>(instance: StructInstance<T>): void {
    this.pushArrayBuffer(instance.buffer);
  }

  /**
   * Get element interpreted as float32.
   * No bounds checking for performance; invalid indices produce undefined behavior.
   */
  getFloat(index: number): number {
    return this.view.getFloat32(index * 4, true);
  }

  /**
   * Get element interpreted as int32.
   * No bounds checking for performance; invalid indices produce undefined behavior.
   */
  getInt(index: number): number {
    return this.view.getInt32(index * 4, true);
  }

  /**
   * Set element as float32.
   * No bounds checking for performance.
   */
  setFloat(index: number, value: number): void {
    this.view.setFloat32(index * 4, value, true);
  }

  /**
   * Set element as int32.
   * No bounds checking for performance.
   */
  setInt(index: number, value: number): void {
    this.view.setInt32(index * 4, value | 0, true);
  }

  /** Remove all elements (capacity retained). */
  clear(): void {
    this._length = 0;
  }

  /** Optionally shrink the buffer to fit current length exactly. */
  shrinkToFit(): void {
    if (this._length === this._capacity) return;
    this.resizeBuffer(Math.max(this._length, 1));
  }

  /** Return a Float32Array view over the used portion (length elements). */
  toFloat32Array(): Float32Array {
    return new Float32Array(this.buffer, 0, this._length);
  }

  /** Return an Int32Array view over the used portion (length elements). */
  toInt32Array(): Int32Array {
    return new Int32Array(this.buffer, 0, this._length);
  }

  /**
   * Return a new ArrayBuffer trimmed to exactly length * 4 bytes containing current elements.
   */
  toArrayBuffer(): ArrayBuffer {
    const sizeBytes = this._length * 4;
    const out = new ArrayBuffer(sizeBytes);
    if (sizeBytes > 0) {
      new Uint8Array(out).set(new Uint8Array(this.buffer, 0, sizeBytes));
    }
    return out;
  }
}

export default Vector;
