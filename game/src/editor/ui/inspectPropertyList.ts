import type {UIPropertyListNode} from "./types";

export interface InspectPropertyListOptions {
    /** Unique id prefix for UIID generation. */
    id: string;
    /** Heading used for the root property list. */
    heading?: string;
    /** Whether to start expanded. Defaults to false for laziness. */
    expanded?: boolean;
    /** Limit recursion depth to avoid blowing up on huge graphs. */
    maxDepth?: number;
}

function getClassName(value: object): string {
    const ctor = (value as any)?.constructor;
    const name = ctor?.name;
    if (typeof name === 'string' && name.length) return name;
    return 'Object';
}

function isObjectLike(v: unknown): v is object {
    return (typeof v === 'object' && v !== null) || typeof v === 'function';
}

function safeToString(v: unknown): string {
    if (typeof v === 'string') return JSON.stringify(v); // include quotes
    if (typeof v === 'number' || typeof v === 'boolean' || typeof v === 'bigint') return String(v);
    if (typeof v === 'symbol') return v.toString();
    if (typeof v === 'undefined') return 'undefined';
    if (v === null) return 'null';

    // Try custom toString without throwing.
    try {
        const s = (v as any)?.toString?.();
        if (typeof s === 'string' && s !== '[object Object]') return s;
    } catch {
        // ignore
    }

    // Fallback: JSON for plain objects if possible.
    try {
        return JSON.stringify(v);
    } catch {
        return Object.prototype.toString.call(v);
    }
}

function typeLabel(v: unknown): string {
    if (v === null) return 'null';
    const t = typeof v;
    if (t !== 'object') return t;

    // object: prefer constructor name
    try {
        const ctorName = (v as any)?.constructor?.name;
        if (typeof ctorName === 'string' && ctorName.length) return ctorName;
    } catch {
        // ignore
    }

    return 'object';
}

function getAllPropertyNamesFromPrototypeChain(obj: object): string[] {
    const names = new Set<string>();

    // Own (incl. non-enumerable), then prototypes. No filtering.
    let proto: any = obj;
    while (proto && proto !== Object.prototype) {
        for (const name of Object.getOwnPropertyNames(proto)) {
            names.add(name);
        }
        proto = Object.getPrototypeOf(proto);
    }

    return [...names].sort();
}

function safeGet(obj: any, key: string): unknown {
    try {
        return obj[key];
    } catch (e: any) {
        return `Error reading: ${e?.message ?? String(e)}`;
    }
}

function stripComments(s: string): string {
    // Remove /* */ and // comments. Good enough for function signatures.
    return s
        .replace(/\/\*[\s\S]*?\*\//g, '')
        .replace(/(^|[^:])\/\/.*$/gm, '$1');
}

function extractParamsFromParenList(paramList: string): string[] | null {
    const cleaned = stripComments(paramList).trim();
    if (!cleaned.length) return [];

    // Split on commas at top-level (ignore commas inside (), [], {}).
    const parts: string[] = [];
    let depthParen = 0;
    let depthBracket = 0;
    let depthBrace = 0;
    let current = '';

    for (let i = 0; i < cleaned.length; i++) {
        const ch = cleaned[i];
        if (ch === '(') depthParen++;
        else if (ch === ')') depthParen = Math.max(0, depthParen - 1);
        else if (ch === '[') depthBracket++;
        else if (ch === ']') depthBracket = Math.max(0, depthBracket - 1);
        else if (ch === '{') depthBrace++;
        else if (ch === '}') depthBrace = Math.max(0, depthBrace - 1);

        if (ch === ',' && depthParen === 0 && depthBracket === 0 && depthBrace === 0) {
            const p = current.trim();
            if (p.length) parts.push(p);
            current = '';
            continue;
        }

        current += ch;
    }

    const last = current.trim();
    if (last.length) parts.push(last);

    // Normalize each part into a short label:
    // - remove TypeScript type annotations (": T")
    // - remove default values ("= ...")
    // Keep rest params and destructuring as-is, trimmed.
    return parts
        .map(p => p.trim())
        .filter(Boolean)
        .map(p =>
            // Remove trailing type annotation.
            // This is heuristic and avoids breaking destructuring like "{a}: Foo".
            p.replace(/\s*:[^=]+(?=$|=)/, '').trim()
                .replace(/\s*=.+$/, '').trim()
        )
        .filter(Boolean);
}

function tryExtractFunctionArgs(fn: (...args: unknown[]) => unknown): string[] | null {
    let src: string;
    try {
        src = Function.prototype.toString.call(fn);
    } catch {
        return null;
    }

    src = src.trim();
    if (!src.length) return null;

    // Native/bound functions often don't have a parsable signature.
    if (/\[native code]/.test(src)) return null;

    // 1) Classic functions: "function name(a, b)" / "async function(a,b)"
    // 2) Methods: "name(a, b) {" / "async name(a, b) {"
    // 3) Arrow: "(a, b) =>" / "a =>" / "async (a) =>"

    // Arrow with parens
    let m: RegExpMatchArray | null = src.match(/^async\s*\(([^)]*)\)\s*=>/) || src.match(/^\(([^)]*)\)\s*=>/);
    if (m?.[1] !== undefined) return extractParamsFromParenList(m[1]);

    // Arrow single param: "x =>" or "async x =>"
    m = src.match(/^async\s+([^=()\s]+)\s*=>/) || src.match(/^([^=()\s]+)\s*=>/);
    if (m?.[1] !== undefined) return [m[1].trim()].filter(Boolean);

    // function/async function
    m = src.match(/^(?:async\s+)?function\b[^()]*\(([^)]*)\)/);
    if (m?.[1] !== undefined) return extractParamsFromParenList(m[1]);

    // Method shorthand (best-effort): "name(a,b) {" or "async name(a,b) {"
    // Avoid matching "get name()" / "set name(v)" here.
    m = src.match(/^(?:async\s+)?(?!get\b)(?!set\b)[^\s(]+\s*\(([^)]*)\)\s*\{/);
    if (m?.[1] !== undefined) return extractParamsFromParenList(m[1]);

    return null;
}

function formatFunctionHeading(propertyName: string, fn: (...args: unknown[]) => unknown): string {
    const args = tryExtractFunctionArgs(fn);
    if (!args) return propertyName;
    return `${propertyName}(${args.join(', ')})`;
}

function isArrayLike(v: unknown): v is any[] {
    return Array.isArray(v);
}

function isSetLike(v: unknown): v is Set<unknown> {
    return typeof Set !== 'undefined' && v instanceof Set;
}

function isMapLike(v: unknown): v is Map<unknown, unknown> {
    return typeof Map !== 'undefined' && v instanceof Map;
}

function isTypedArray(v: unknown): v is ArrayBufferView {
    // Covers Uint8Array, Float32Array, etc. (but not DataView).
    return typeof ArrayBuffer !== 'undefined'
        && typeof ArrayBuffer.isView === 'function'
        && ArrayBuffer.isView(v)
        && Object.prototype.toString.call(v) !== '[object DataView]';
}

function formatIndex(i: number): string {
    return `[${i}]`;
}

function formatMapKey(key: unknown): string {
    // Keep headings short but stable-ish.
    if (typeof key === 'string') return JSON.stringify(key);
    if (typeof key === 'number' || typeof key === 'boolean' || typeof key === 'bigint') return String(key);
    if (key === null) return 'null';
    if (typeof key === 'undefined') return 'undefined';
    if (typeof key === 'symbol') return key.toString();

    // Objects as keys: show type + maybe a helpful string.
    const label = typeLabel(key);
    const s = safeToString(key);
    if (s && s !== '[object Object]' && s !== '{}') return `${label}(${s})`;
    return label;
}

/**
 * Build an expandable UIPropertyList tree that can inspect any JS value.
 *
 * - Primitives: a leaf node with stringified value.
 * - Objects/functions: a list where the fieldWidget shows the class name, and
 *   the children list (properties + methods) is populated lazily when expanded.
 */
export function inspectPropertyList(value: unknown, options: InspectPropertyListOptions): UIPropertyListNode {
    const maxDepth = options.maxDepth ?? 50;
    const heading = options.heading ?? ' ';

    const build = (v: unknown, id: string, nodeHeading: string, depth: number): UIPropertyListNode => {
        // Functions: treat as a leaf (no children / no prototype chain expansion)
        if (typeof v === 'function') {
            const fn = v as (...args: unknown[]) => unknown;
            const fnHeading = nodeHeading;
            return new UIPropertyItem({
                id: new UIID(id),
                label: fnHeading,
                children: [new UIText({text: typeLabel(v)})]
            });
        }

        // Primitive / null / undefined
        if (!isObjectLike(v)) {
            const valueStr = safeToString(v);
            const label = nodeHeading.length ? `${nodeHeading}: ${valueStr}` : valueStr;
            return new UIPropertyItem({
                id: new UIID(id),
                label,
                children: [new UIText({text: typeLabel(v)})]
            });
        }

        const obj = v as any as object;

        const className = getClassName(obj);

        const list = new UIPropertyList({
            id: new UIID(id),
            heading: nodeHeading,
            expanded: options.expanded ?? false,
            inline: true,
            fieldWidget: new UIText({text: className}),
            onChange: (expanded) => {
                if (!expanded) return;
                if (list.children.length > 0) return; // already populated

                if (depth >= maxDepth) {
                    list.children.push(new UIPropertyItem({
                        id: new UIID(`${id}.maxDepth`),
                        label: '…',
                        children: [new UIText({text: `Max depth (${maxDepth}) reached`})]
                    }));
                    return;
                }

                // Special cases: show contents for common collection types.
                if (isArrayLike(obj)) {
                    const arr = obj;
                    for (let i = 0; i < arr.length; i++) {
                        const childId = `${id}.item.${i}`;
                        list.children.push(build(arr[i], childId, formatIndex(i), depth + 1));
                    }

                    if (arr.length === 0) {
                        list.children.push(new UIPropertyItem({
                            id: new UIID(`${id}.empty`),
                            label: '(empty)'
                        }));
                    }
                    return;
                }

                if (isTypedArray(obj)) {
                    // Typed arrays can be huge, but depth limit + laziness help.
                    const ta = obj as any as { length: number; [k: number]: unknown };
                    const len = ta.length;
                    for (let i = 0; i < len; i++) {
                        const childId = `${id}.item.${i}`;
                        list.children.push(build(ta[i], childId, formatIndex(i), depth + 1));
                    }

                    if (len === 0) {
                        list.children.push(new UIPropertyItem({
                            id: new UIID(`${id}.empty`),
                            label: '(empty)'
                        }));
                    }
                    return;
                }

                if (isSetLike(obj)) {
                    let i = 0;
                    for (const item of obj.values()) {
                        const childId = `${id}.value.${i}`;
                        list.children.push(build(item, childId, formatIndex(i), depth + 1));
                        i++;
                    }

                    if (i === 0) {
                        list.children.push(new UIPropertyItem({
                            id: new UIID(`${id}.empty`),
                            label: '(empty)'
                        }));
                    }
                    return;
                }

                if (isMapLike(obj)) {
                    let i = 0;
                    for (const [k, val] of obj.entries()) {
                        const keyLabel = formatMapKey(k);
                        const safeKeyPart = String(i);
                        const childId = `${id}.entry.${safeKeyPart}`;
                        list.children.push(build(val, childId, `[${keyLabel}]`, depth + 1));
                        i++;
                    }

                    if (i === 0) {
                        list.children.push(new UIPropertyItem({
                            id: new UIID(`${id}.empty`),
                            label: '(empty)'
                        }));
                    }
                    return;
                }

                const memberNames = getAllPropertyNamesFromPrototypeChain(obj);

                for (const name of memberNames) {
                    const childId = `${id}.member.${name}`;
                    const childVal = safeGet(obj as any, name);

                    const displayHeading = typeof childVal === 'function'
                        ? formatFunctionHeading(name, childVal as (...args: unknown[]) => unknown)
                        : name;

                    list.children.push(build(childVal, childId, displayHeading, depth + 1));
                }

                if (memberNames.length === 0) {
                    list.children.push(new UIPropertyItem({
                        id: new UIID(`${id}.empty`),
                        label: '(none)'
                    }));
                }
            }
        });

        return list;
    };

    return build(value, options.id, heading, 0);
}
