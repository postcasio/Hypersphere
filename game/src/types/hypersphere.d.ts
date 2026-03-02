/**
 * Hypersphere Engine TypeScript Declarations
 * Generated from src/Script/Api/* JSClass bindings.
 */


/**
 * Console exposed by the engine for logging.
 * Non-constructible; available as the global `console`.
 */
declare class Console {
    private constructor();

    /**
     * Writes a message to the engine console.
     * @param message Any value; will be stringified by the engine.
     */
    log(...args: any[]): void;

    /**
     * Writes an error message to the engine console.
     * @param message Any value; will be stringified by the engine.
     */
    error(...args: any[]): void;

    /**
     * Writes a warning message to the engine console.
     * @param message Any value; will be stringified by the engine.
     */
    warn(...args: any[]): void;

    /**
     * Writes an informational message to the engine console.
     * @param message Any value; will be stringified by the engine.
     */
    info(...args: any[]): void;
}

/**
 * Root application object provided by the engine.
 * Non-constructible; available as the global `app`.
 */
declare class Application {
    /** Render subsystem entry point. */
    readonly renderContext: RenderContext;
    /** Host window and input surface. */
    readonly window: Window;

    private constructor();

    /**
     * Registers a callback invoked every render frame.
     * @param callback Function called once per frame during the render phase.
     */
    onRender(callback: () => void): void;

    /**
     * Registers an update callback invoked with the frame delta time.
     * @param callback Function called every frame with the delta time in seconds.
     */
    onUpdate(callback: (deltaTime: number) => void): void;
}


interface ReadImageOptions {
    format?: ImageFormat
    mipLevels?: number;
}

/**
 * File system API.
 * Non-constructible; exposed as the global `fs`.
 */
declare class FileSystem {
    private constructor();

    /**
     * Reads a text file as UTF-8.
     * @param path Path to the file.
     * @returns Promise resolving to the file contents as a string.
     */
    readText(path: string): Promise<string>;

    /**
     * Reads a file as binary.
     * @param path Path to the file.
     * @returns Promise resolving to the file data as an ArrayBuffer.
     */
    readBinary(path: string): Promise<ArrayBuffer>;

    /**
     * Writes UTF-8 text to a file.
     * @param path Path to the file to write.
     * @param content Text content to write.
     * @returns Promise that resolves when the operation completes.
     */
    writeText(path: string, content: string): Promise<void>;

    /**
     * Writes binary data to a file.
     * @param path Path to the file to write.
     * @param data Data to write (ArrayBuffer, TypedArray, or DataView).
     * @returns Promise that resolves when the operation completes.
     */
    writeBinary(path: string, data: ArrayBuffer | ArrayBufferView): Promise<void>;

    /**
     * Reads an image file asynchronously and returns an engine Image object.
     * @param path Path to the image file (png, jpg, etc.).
     * @param format Optional image format override. Defaults to ImageFormat.eR8G8B8A8Srgb.
     * @returns Promise resolving to an Image.
     */
    readImage(path: string, options?: ReadImageOptions): Promise<Image>;

    /**
     * Write an Image object to a file.
     * @param path Path to the output image file.
     * @param image Image object to write.
     * @returns Promise that resolves when the operation completes.
     */
    writeImage(path: string, image: Image): Promise<void>;

    /**
     * Reads a model file and returns an AiScene object.
     * @param path Path to the model file (e.g., .obj, .gltf).
     * @return Promise resolving to an AiScene representing the model.
     */
    readModel(path: string): Promise<AiScene>;

    /**
     * Creates a directory at the given path. If the directory already exists, this is a no-op.
     * @param path Directory path to create.
     * @returns True if the directory was created or already exists, false on error.
     */
    createDirectory(path: string): boolean;

    /**
     * Returns true if the given path exists in the file system.
     * @param path Path to check.
     */
    fileExists(path: string): boolean;

    /**
     * List files in the given directory.
     * @param path Directory path.
     * @returns Array of directory entries
     */
    list(path: string): DirectoryEntry[];

    /**
     * Checks if the given path is a directory.
     * @param path Path to check.
     * @returns True if the path is a directory, false otherwise.
     */
    isDirectory(path: string): boolean;

    /**
     * Get information about a file or directory.
     * @param path Path to the file or directory.
     * @returns DirectoryEntry object with information.
     */
    stat(path: string): DirectoryEntry;

    /**
     * Gets a path relative to another path.
     * @param path The path.
     * @param relativeTo Path it should be relative to.
     * @returns The path relative to the other path.
     */
    pathRelativeTo(path: string, relativeTo: string): string;
}

declare interface DirectoryEntry {
    path: string;
    filename: string;
    size: number;
    isDirectory: boolean;
    modified: number;
}

/** Engine window abstraction. */
declare class Window {
    /** Window title. */
    title: string;

    private constructor();

    openFileDialog(defaultPath: string, filters: FileDialogFilter[]): string | null;
    saveFileDialog(defaultPath: string, filters: FileDialogFilter[]): string | null;
}

declare interface FileDialogFilter {
    name: string;
    extensions: string;
}

declare class Crypto {
    private constructor();

    /** Generates a new UUID v4 string. */
    randomUUID(): string;

    /** Fills the given TypedArray with cryptographically secure random bytes. */
    getRandomValues<T extends ArrayBufferView>(array: T): T;
}

/**
 * File abstraction for reading and writing.
 * Provides methods to read, write, and inspect file state.
 */
declare class File {
    private constructor();

    /**
     * Read up to `size` bytes (default 1024) and return an ArrayBuffer.
     * @param size Optional number of bytes to read.
     */
    read(size?: number): ArrayBuffer;

    /**
     * Read the remainder of the file and return an ArrayBuffer.
     */
    readAll(): ArrayBuffer;

    /**
     * Write bytes from an ArrayBuffer or TypedArray. Returns number of bytes written.
     */
    write(data: ArrayBuffer | ArrayBufferView): number;

    /**
     * Close the file handle.
     */
    close(): void;

    /**
     * Returns true if end-of-file has been reached.
     */
    eof(): boolean;
}

/**
 * Subprocess represents a spawned child process.
 * Constructing a Subprocess starts the process.
 */
declare class Subprocess {
    /**
     * @param argv Array of command and arguments (e.g. ["/bin/ls", "-la"]).
     * @param options Optional bitmask of SubprocessOption flags.
     */
    constructor(argv: string[], options?: number);

    /**
     * Wait for the subprocess to exit and return its exit code.
     */
    join(): number;

    readonly stdin: File;
    readonly stdout: File;
    readonly stderr: File;
}

/**
 * Flags available when creating a subprocess.
 */
declare enum SubprocessOption {
    CombinedStdoutStderr,
    InheritEnvironment,
    EnableAsync,
    NoWindow,
    SearchUserPath,
}

declare class TextEncoder {
    constructor();

    encode(input: string): ArrayBuffer;
}

declare class TextDecoder {
    constructor(encoding?: string);

    decode(input: ArrayBuffer): string;
}

declare class Dispatch {
    after(frames: number, callback: () => void): Job;
    repeat(frames: number, callback: () => void): Job;
}

declare class Job {
    dispose(): void;
}

/** Application singleton. */
declare const app: Application;
/** Console singleton. */
declare const console: Console;
/** File system singleton. */
declare const fs: FileSystem;
/** Crypto singleton. */
declare const crypto: Crypto;
/** Dispatch singleton for scheduling tasks. */
declare const dispatch: Dispatch;

declare type FileWatcherEventCallback = (dir: string, filename: string, action: FileWatchAction, oldFilename: string) => void;

declare interface FileWatcherOptions {
    onEvent: FileWatchEventCallback;
}

/** Opaque watch handle returned by FileWatch.addWatch(). */
declare class WatchHandle {
    private constructor();
}

/**
 * Watches directories for filesystem changes.
 */
declare class FileWatcher {
    constructor(options: FileWatcherOptions);

    /** JS callback invoked on file events. */
    onEvent: FileWatcherEventCallback | null;

    /** Add a watch for a directory; returns an opaque handle. */
    addWatch(dir: string, recursive: boolean): WatchHandle;

    /** Remove a previous watch by handle. */
    removeWatch(handle: WatchHandle): void;

    /** Start the underlying watcher processing. */
    start(): void;

    /** Process events. */
    processEvents(): void;
}

/**
 * Enum-like global object with numeric values matching `efsw::Action`.
 */
declare enum FileWatchAction {
    Add,
    Delete,
    Modified,
    Moved
};

