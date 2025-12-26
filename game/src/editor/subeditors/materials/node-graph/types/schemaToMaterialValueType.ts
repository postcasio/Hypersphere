import type {Schema} from "../../../../../StructDesc";
import {ArraySchema, StructSchema} from "../../../../../StructDesc";
import type {MaterialValueType} from "./MaterialValueType";
import {
    bool,
    float,
    int,
    uint,
    ivec2,
    ivec3,
    ivec4,
    mat3,
    mat4,
    quat,
    uvec2,
    uvec3,
    uvec4,
    vec2,
    vec3,
    vec4,
    arrayOf
} from "../types";
import {structOf} from "./MaterialStructType";

/**
 * Convert a runtime StructDesc schema into a material graph value type.
 *
 * Notes:
 * - Nested structs are supported (as `structOf(schema)`), but the struct must be registered in `MaterialGraph.structRegistry`
 *   so it gets a valid GLSL name.
 */
export function schemaToMaterialValueType(schema: Schema): MaterialValueType {
    if (schema instanceof ArraySchema) {
        return arrayOf(schemaToMaterialValueType(schema.element) as any, schema.length);
    }

    if (schema instanceof StructSchema) {
        return structOf(schema);
    }

    const label = (schema as any).label as string | undefined;
    switch (label) {
        case 'bool':
            return bool();
        case 'f32':
            return float();
        case 'i32':
            return int();
        case 'u32':
            return uint();

        case 'vec2':
            return vec2();
        case 'vec3':
            return vec3();
        case 'vec4':
            return vec4();

        case 'ivec2':
            return ivec2();
        case 'ivec3':
            return ivec3();
        case 'ivec4':
            return ivec4();

        case 'uvec2':
            return uvec2();
        case 'uvec3':
            return uvec3();
        case 'uvec4':
            return uvec4();

        case 'mat3':
            return mat3();
        case 'mat4':
            return mat4();

        case 'quat':
            return quat();

        default:
            throw new Error(`Unsupported schema label for material graph: ${label ?? 'unknown'}`);
    }
}
