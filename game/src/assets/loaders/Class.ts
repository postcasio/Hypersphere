import type {Loader} from "./Loader";

import {Class, type ClassScript} from "../Class";
import {path} from "../../utils";
import {type AssetRecord, Library} from "../../library/Library";

import {z} from "zod";
import {AssetID} from "../AssetID";
import type {HypergraphType} from "../../hypergraph/types/HypergraphType";
import {SerializedGraphSchema} from "../../editor/node-graph/Serializer";
import {Hypergraph} from "../../hypergraph/Hypergraph";

export const ClassScriptRefSchema = z.object({
    code: z.string(),
});

export const ClassInfoSchema = z.union([
    ClassScriptRefSchema,
]);

export const ClassTypeSchema = z.object({
    id: z.string(),
    args: z.unknown()
});

export const ClassMethodArgumentDataSchema = z.object({
    name: z.string(),
    type: ClassTypeSchema
});

export type ClassMethodArgumentData = z.input<typeof ClassMethodArgumentDataSchema>;

export const ClassMethodDataSchema = z.object({
    name: z.string(),
    returnType: ClassTypeSchema,
    arguments: z.array(ClassMethodArgumentDataSchema),
    graph: SerializedGraphSchema.optional(),
});

export type ClassMethodData = z.output<typeof ClassMethodDataSchema>;

export const ClassPropertyDataSchema = z.object({
    name: z.string(),
    type: ClassTypeSchema,
    initialValue: z.unknown(),
});

export type ClassPropertyData = z.output<typeof ClassPropertyDataSchema>;

export const ClassDataSchema = z.object({
    name: z.string().optional(),
    methods: z.array(ClassMethodDataSchema).optional(),
    properties: z.array(ClassPropertyDataSchema).optional(),
    script: ClassInfoSchema,
    parent: z.string().optional(),
    parentType: ClassTypeSchema.optional()
});

export type ClassData = z.output<typeof ClassDataSchema>;

export class ClassLoader implements Loader<Class> {
    static getType(typeData: z.infer<typeof ClassTypeSchema>): HypergraphType {
        const typeConstructor = Hypergraph.typeRegistry.getById(new AssetID(typeData.id));
        if (!typeConstructor) {
            throw new Error(`Type with id ${typeData.id} not found in TypeRegistry`);
        }

        const args = (typeConstructor as any).deserialize(typeData.args);

        return new typeConstructor(args) as HypergraphType;
    }

    async load(library: Library, assetRecord: AssetRecord): Promise<Class> {
        const assetPath = library.resolveAssetPath(assetRecord);
        const fallbackName = path.filename(assetPath);

        const text = await fs.readText(assetPath);
        const raw = JSON.parse(text);
        const data = ClassDataSchema.parse(raw);

        const name = data.name ?? fallbackName;

        return new Class({
            id: assetRecord.id,
            name,
            script: data.script as ClassScript<object>,
            parent: data.parent ? await library.loadAsset<Class>(Class, new AssetID(data.parent)) : undefined,
            parentType: data.parentType ? ClassLoader.getType(data.parentType) : undefined,
            methods: (data.methods ?? []).map(m => {
                const returnType = ClassLoader.getType(m.returnType);
                const args = m.arguments.map(arg => ({
                    name: arg.name,
                    type: ClassLoader.getType(arg.type)
                }));

                return {
                    name: m.name,
                    returnType,
                    arguments: args
                };
            }),
            properties: (data.properties ?? []).map(p =>
            {
                const type = ClassLoader.getType(p.type);
                return {
                    name: p.name,
                    type,
                    initialValue: type.deserializeValue(p.initialValue)
                }
            })
        });
    }
}

