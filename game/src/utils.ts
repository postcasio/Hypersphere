export function isObject(obj: any): obj is object {
    return obj !== null && typeof obj === 'object';
}

export function lerp(a: number, b: number, t: number): number {
    return a + (b - a) * t;
}

export function resolveValue<T>(value: T | (() => T)): T {
    if (typeof value === 'function') {
        return (value as () => T)();
    }
    return value;
}

export function clamp(value: number, min: number, max: number): number {
    return Math.min(Math.max(value, min), max);
}


const pathUtils = {
    join(...parts: string[]): string {
      return parts.join("/");
    },
    filename: (path: string): string => {
        const parts = path.split("/");
        return parts[parts.length - 1] || "";
    },
    dirname: (path: string): string => {
        const parts = path.split("/");
        parts.pop();
        return parts.join("/") || "/";
    },
    basename: (path: string, ext?: string): string => {
        let filename = pathUtils.filename(path);
        if (ext && filename.endsWith(ext)) {
            filename = filename.slice(0, -ext.length);
        }
        else {
            const dotIndex = filename.lastIndexOf(".");
            if (dotIndex !== -1) {
                filename = filename.slice(0, dotIndex);
            }
        }
        return filename;
    },
    extension(path: string) {
        const filename = pathUtils.filename(path);
        const dotIndex = filename.lastIndexOf(".");
        if (dotIndex !== -1) {
            return filename.slice(dotIndex + 1);
        }
        return "";
    }
};

export const path = pathUtils;

/**
 * Create a debounced version of `fn` that schedules execution via global `dispatch.after`.
 * If the returned function is called again before the wait time elapses, the previous job is cancelled.
 * The returned function has a `.cancel()` method to cancel any pending call.
 */
export function debounce<T extends (...args: any[]) => any>(fn: T, wait: number) {
    let job: any = null;

    const debounced = function(this: any, ...args: Parameters<T>) {
        // cancel previous job if it exists
        if (job) {
            try { job.dispose(); } catch (_) { /* ignore */ }
            job = null;
        }

        // const ctx = this;
        // schedule a new job using the global dispatch
        job = dispatch.after(wait, () => {
            job = null;
            fn.apply(this, args as any);
        });
    } as ((...args: Parameters<T>) => void) & { cancel?: () => void };

    debounced.cancel = () => {
        if (job) {
            try { job.dispose(); } catch (_) { /* ignore */ }
            job = null;
        }
    };

    return debounced as ((...args: Parameters<T>) => void) & { cancel(): void };
}

/** debounced decorator
 * class A {
 *     @debounced(200)
 *     method() { ... }
 * }
 * @param wait
 */
export function debounced<T extends (...args: any[]) => any>(wait: number) {
    return (originalMethod: T, context: ClassMethodDecoratorContext) => {
        return debounce(originalMethod, wait);
    }
}

