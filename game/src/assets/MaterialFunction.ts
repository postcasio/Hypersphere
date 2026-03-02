import {Asset} from "./Asset";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import type {MaterialValueType} from "../editor/subeditors/materials/node-graph/types/MaterialValueType";
import type {Value} from "../editor/node-graph/Value";

export interface MaterialFunctionSerializedType {
    /** Type registry id as string. */
    id: string;
    /** Type constructor args (via ValueType.serialize()). */
    args: unknown;
}

export interface MaterialFunctionInputParameter {
    /** Parameter name as exposed to callers (e.g. "Roughness"). */
    name: string;
    /** Mangled name used in the generated GLSL code. */
    mangled: string;
    /** Material value type instance (e.g. vec3(), float(), texture2D()). */
    type: MaterialValueType;
    /** Default value used when caller doesn't provide one (JSON-serializable). */
    defaultValue?: Value<MaterialValueType>;
}

export interface MaterialFunctionOutputAttribute {
    /** Attribute name as exposed to callers (e.g. "Value"). */
    name: string;
    /** Mangled name used in the generated GLSL code. */
    mangled: string;
    /** Material value type instance (e.g. vec3(), float(), texture2D()). */
    type: MaterialValueType;
}

export interface MaterialFunctionOptions {
    id: AssetID;
    name?: string;

    /** Render/compile name. Should be `${LibraryName}_${FunctionName}`. */
    functionName: string;

    /** Compiled GLSL function source (full text). */
    source: string;

    /**
     * List of include files that this function depends on (e.g. ["pbr", "noise"]).
     * Stored without extension/path; runtime decides how to resolve.
     */
    includes?: string[];

    /**
     * List of other MaterialFunctions (by AssetID) that this function depends on.
     * Used so the compiler/runtime can pull in dependent function sources.
     */
    includeFunctions?: AssetID[];

    /** Serialized node graph for this function. */
    graph?: unknown;

    /**
     * Declared input parameters for the function.
     * This is used by the editor + compiler function-mode contract.
     */
    inputs?: MaterialFunctionInputParameter[];

    /**
     * Declared outputs for the function's enforced output node.
     * This is used by the editor + compiler function-mode contract.
     */
    outputs: MaterialFunctionOutputAttribute[];
}

@Library.assetClassRegistry.register({
    id: new AssetID('ee7b4ef4-1a59-44f2-bc35-71d41acf62f7'),
    name: 'MaterialFunction',
    description: 'A reusable function for use in material shaders.'
})
export class MaterialFunction extends Asset {
    functionName: string;
    source: string;
    includes: string[];
    includeFunctions: AssetID[];
    graph?: unknown;
    inputs: MaterialFunctionInputParameter[];
    outputs: MaterialFunctionOutputAttribute[];

    constructor(options: MaterialFunctionOptions) {
        super(options.id, options.name ?? "UnnamedMaterialFunction");
        this.functionName = options.functionName;
        this.source = options.source;
        this.includes = options.includes ?? [];
        this.includeFunctions = options.includeFunctions ?? [];
        this.graph = options.graph;
        this.inputs = options.inputs ?? [];
        this.outputs = options.outputs;
    }

    dispose(): void {
        // No GPU resources owned.
    }

    clone(): MaterialFunction {
        return new MaterialFunction({
            id: AssetID.Null,
            name: this.name,
            functionName: this.functionName,
            source: this.source,
            includes: [...this.includes],
            includeFunctions: [...this.includeFunctions],
            graph: this.graph ? JSON.parse(JSON.stringify(this.graph)) : undefined,
            inputs: this.inputs.map(i => ({...i})),
            outputs: this.outputs.map(o => ({...o}))
        });
    }
}
