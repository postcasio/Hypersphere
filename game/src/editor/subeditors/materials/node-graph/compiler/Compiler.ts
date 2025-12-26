import type {MaterialNode} from "../MaterialNode";
import type {MaterialAttribute} from "../MaterialAttribute";
import type {MaterialValueType} from "../types/MaterialValueType";
import type {Value} from "../../../../node-graph/Value";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {GlslCompiler} from "./GlslCompiler";
import {type FieldMap, struct} from "../../../../../StructDesc";
import type {AssetID} from "../../../../../assets/AssetID";
import type {TextureUniform} from "../../../../../assets/Material";
import {MaterialFunction} from "../../../../../assets";
import {game} from "../../../../../main";

export interface ShaderParameter<T = any> {
    name: string;
    mangled: string;
    type: MaterialValueType<T>;
    attribute: MaterialAttribute;
    defaultValue: Value<MaterialValueType<T>>;
    isTexture: boolean;
}

export interface ShaderVariable {
    name: string;
    mangled: string;
    type: MaterialValueType;
    attribute: MaterialAttribute;
}

export interface ShaderTempVariable {
    name: string;
    type: MaterialValueType;
    node: MaterialNode;
}

export type CompilerMode = 'shader' | 'function';

export interface CompileFunctionOptions {
    /** GLSL function name to emit. */
    functionName: string;
    /** Optional version line. Defaults to 450 if omitted. */
    glslVersion?: string;
}

export interface FunctionStructMember {
    name: string;
    attribute: MaterialAttribute;
    mangled: string;
    type: MaterialValueType;
}

export class Compiler {
    visitedNodes: Set<MaterialNode> = new Set();
    parameters: Map<MaterialAttribute, ShaderParameter> = new Map();
    variables: Map<MaterialAttribute, ShaderVariable> = new Map();
    renames: Map<MaterialAttribute, string> = new Map();
    tempVariables: ShaderTempVariable[] = [];
    includes: Set<string> = new Set();
    includeFunctions: Set<MaterialFunction> = new Set();
    code: string[] = [];

    mode: CompilerMode = 'shader';
    compileFunctionOptions: CompileFunctionOptions | null = null;
    functionStructMembers: FunctionStructMember[] = [];

    private reset() {
        this.visitedNodes.clear();
        this.parameters.clear();
        this.variables.clear();
        this.renames.clear();
        this.tempVariables = [];
        this.includes.clear();
        this.includeFunctions.clear();
        this.code = [];
        this.mangleCounter = 0;
    }

    /** Includes collected from visited nodes (raw names as declared by nodes). */
    getIncludesList(): string[] {
        return [...this.includes];
    }

    async compile(entryNode: MaterialNode): Promise<ArrayBuffer> {
        this.reset();
        this.mode = 'shader';
        await this.visitNode(entryNode);

        const glslCompiler = new GlslCompiler();
        return await glslCompiler.compile(this.getSource(), {stage: 'fragment'});
    }

    /**
     * Compile the graph starting at entryNode into a reusable GLSL function.
     *
     * The entry node is expected to represent the function output contract (a dedicated output node).
     */
    async compileFunctionSource(entryNode: MaterialNode, options: CompileFunctionOptions): Promise<string> {
        this.compileFunctionOptions = options;
        this.reset();
        this.mode = 'function';
        await this.visitNode(entryNode);
        return this.getFunctionSource(entryNode, options);
    }

    addRename(outAttr: MaterialAttribute<MaterialValueType, MaterialValueType[]>, sceneUniform: string) {
        this.renames.set(outAttr, sceneUniform);
    }

    private async visitNode(node: MaterialNode) {
        if (this.visitedNodes.has(node)) return;

        this.visitedNodes.add(node);

        for (const attribute of node.attributes) {
            const isParameterized = attribute.isParameterized;
            const isConnected = attribute.isConnected();
            const isInputAttribute = attribute.ioType === AttributeIO.Input;
            const isOutputAttribute = attribute.ioType === AttributeIO.Output;

            if ((isParameterized && ((isInputAttribute && !isConnected) || isOutputAttribute)) ||
                (isInputAttribute && !isConnected && !isParameterized && (attribute.type.name == 'texture2D' || attribute.type.name == 'textureCube')) ||
                (isOutputAttribute && isConnected && (attribute.type.name == 'texture2D' || attribute.type.name == 'textureCube'))) {

                this.parameters.set(attribute, {
                    name: (attribute.isParameterized && attribute.parameterName) || attribute.title,
                    mangled: `${this.mangleName((attribute.isParameterized && attribute.parameterName) || attribute.title, 'p_')}`,
                    type: attribute.type,
                    attribute,
                    defaultValue: attribute.value,
                    isTexture: (attribute.type.name == 'texture2D' || attribute.type.name == 'textureCube')
                });
            }


            if (isOutputAttribute && isConnected) {
                this.variables.set(attribute, {
                    name: attribute.title,
                    mangled: this.mangleName(attribute.title, 'v_'),
                    type: attribute.type,
                    attribute
                });
            }

            if (isInputAttribute && isConnected) {
                const connections = attribute.getConnections();

                for (const connection of connections) {
                    await this.visitNode(connection.fromNode as MaterialNode);
                }
            }
        }

        console.log(`Node ${node.constructor.name} includes: ${node.includes}`);

        this.includes = this.includes.union(new Set(node.includes));
        this.includeFunctions = this.includeFunctions.union(new Set(node.includeFunctions));

        for (const fn of node.includeFunctions) {
            this.includes = (await this.getFunctionIncludes(fn)).union(this.includes);
            this.includeFunctions = (await this.getFunctionIncludeFunctions(fn)).union(this.includeFunctions);
        }

        this.code.push(...node.getCode(this));
    }

    private async getFunctionIncludes(fn: MaterialFunction): Promise<Set<string>> {
        let includes = new Set<string>(fn.includes);
        for (const includedFnID of fn.includeFunctions) {
            const fn = await game.library.loadAsset(MaterialFunction, includedFnID);

            includes = includes.union(await this.getFunctionIncludes(fn.asset!));
        }

        console.log(`Function ${fn.name} adds includes: ${[...includes]}`);

        return includes;
    }

    private async getFunctionIncludeFunctions(fn: MaterialFunction): Promise<Set<MaterialFunction>> {
        let includeFunctions = new Set<MaterialFunction>();
        for (const includedFnID of fn.includeFunctions) {
            const fn = await game.library.loadAsset(MaterialFunction, includedFnID);

            includeFunctions.add(fn.asset!);
            const childIncludes = await this.getFunctionIncludeFunctions(fn.asset!);
            includeFunctions = includeFunctions.union(childIncludes);
        }

        return includeFunctions;
    }

    getSource() {
        const lines: string[] = ['#version 450'];

        // Includes
        for (const include of this.includes) {
            lines.push(`#include "includes/${include}.glsl"`);
        }

        for (const func of this.includeFunctions) {
            lines.push(func.source);
        }

        lines.push('');

        // Parameters
        if (this.parameters.size > 0) {
            lines.push('layout(std140, set = 2, binding = 0) uniform MaterialUniform {');

            for (const param of this.parameters.values()) {
                lines.push(`${param.type.getGlslName()} ${param.mangled}; // Default: ${param.type.getGlslValue(param.defaultValue)}`);
            }

            lines.push('} Material;');

            lines.push('');
        }

        lines.push('void main() {');
        lines.push(...this.code);
        lines.push('}');

        return lines.join("\n");
    }

    private getFunctionSource(entryNode: MaterialNode, options: CompileFunctionOptions) {
        const lines: string[] = [];

        lines.push(`struct ${this.getFunctionStructType()} {`);

        for (const member of this.functionStructMembers) {
            lines.push(`    ${member.type.getGlslName()} ${member.mangled};`);
        }

        lines.push('};');

        const params: string[] = [];
        for (const param of this.parameters.values()) {
            params.push(`${param.type.getGlslName()} ${param.mangled}`);
        }

        lines.push(`${this.getFunctionStructType()} ${options.functionName}(${params.join(', ')}) {`);
        lines.push(...this.code);
        lines.push('}');

        return lines.join("\n");
    }

    getAttributeValue(attr: MaterialAttribute): string {
        if (attr.ioType === AttributeIO.Input && attr.isConnected()) {
            return this.getAttributeValue(attr.getConnections()[0]!.fromAttribute);
        }

        if (this.renames.has(attr)) {
            return this.renames.get(attr)!;
        }

        if (this.parameters.has(attr)) {
            if (this.mode === 'function') {
                return `${this.parameters.get(attr)!.mangled}`;
            }
            return `Material.${this.parameters.get(attr)!.mangled}`;
        }
        if (this.variables.has(attr)) {
            return this.variables.get(attr)!.mangled;
        }

        return attr.value.type.getGlslValue(attr.value);
    }

    private mangleCounter = 0;

    mangleName(baseName: string, prefix?: string): string {
        return `${prefix ?? ''}${baseName.replace(/[^a-zA-Z0-9_]/, '_')}_${this.mangleCounter++}`;
    }

    mangleTempName(baseName: string): string {
        return this.mangleName(baseName, 't_');
    }

    getAttributeIdentifier(materialAttribute: MaterialAttribute) {
        if (this.parameters.has(materialAttribute)) {
            return this.parameters.get(materialAttribute)!.mangled;
        }
        if (this.variables.has(materialAttribute)) {
            return this.variables.get(materialAttribute)!.mangled;
        }

        throw new Error(`Attribute ${materialAttribute.title} has no associated identifier.`);
    }

    getUniformSchema() {
        if (this.parameters.size === 0 || this.mode === 'function') {
            return undefined;
        }

        const schemaFields: FieldMap = {};

        for (const param of this.parameters.values()) {
            schemaFields[param.mangled] = param.type.getSchema(param.attribute.value);
        }

        return struct(schemaFields, {
            description: 'Material Uniforms',
            alignment: 'std140'
        });
    }

    getTextureUniforms() {
        const uniforms: TextureUniform[] = [];

        if (this.mode === 'function') {
            return uniforms;
        }

        for (const param of this.parameters.values()) {
            if (param.isTexture) {
                uniforms.push({
                    name: param.name,
                    type: param.type.name as 'texture2D' | 'textureCube',
                    defaultAsset: (param.defaultValue.data as AssetID)
                });
            }
        }

        return uniforms;
    }

    getFunctionStructType() {
        return (this.compileFunctionOptions?.functionName || 'MaterialFunction') + '_Result';
    }

    setFunctionStructMembers(outputs: FunctionStructMember[]) {
        this.functionStructMembers = outputs;
    }

    getIncludedFunctionIDs() {
        return [...this.includeFunctions].map(fn => fn.id);
    }
}