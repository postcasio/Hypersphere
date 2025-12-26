import {z} from "zod";
import type {Graph, NodeAttributeType} from "./Graph";
import {Node} from "./Node";
import type {Attribute, AttributeValueType} from "./Attribute";
import type {ValueType} from "./ValueType";
import type {ConstructorType} from "../../types";
import {MaterialGraph} from "../subeditors/materials/node-graph/MaterialGraph";
import {AssetID} from "../../assets/AssetID";
import type {MaterialValueType} from "../subeditors/materials/node-graph/types/MaterialValueType";
import type {Registry} from "../Registry";

const SerializedTypeSchema = z.object({
    id: z.string().transform(v => new AssetID(v)),
    args: z.any()
});

type SerializedType = z.input<typeof SerializedTypeSchema>;

// Zod schemas for the serialized graph
const SerializedAttributeSchema = z.object({
    id: z.number(),
    ioType: z.number(),
    title: z.string().optional(),
    type: SerializedTypeSchema,
    validTypes: z.array(SerializedTypeSchema).optional(),
    value: z.unknown(),
    isParameterizable: z.boolean().optional(),
    isParameterized: z.boolean().optional(),
    parameterName: z.string().optional(),
    isModifiable: z.boolean().optional(),
    fieldOnly: z.boolean().optional()
});

type SerializedAttribute = z.input<typeof SerializedAttributeSchema>;

const SerializedNodeSchema = z.object({
    id: z.number(),
    nodeId: z.string().optional().transform(v => new AssetID(v)),
    name: z.string().optional(),
    attributes: z.array(SerializedAttributeSchema),
    attributeRefs: z.record(z.string(), z.number().optional()),
    assetRefs: z.record(z.string(), z.string().optional()).optional(),
    alwaysOpen: z.boolean().optional(),
    position: z.tuple([z.number(), z.number()]).transform(v => new Vec2(...v)),
});

type SerializedNode = z.input<typeof SerializedNodeSchema>;

const SerializedEdgeSchema = z.object({
    fromAttributeId: z.number(),
    toAttributeId: z.number(),
});

type SerializedEdge = z.input<typeof SerializedEdgeSchema>;

export const SerializedGraphSchema = z.object({
    version: z.number().default(1),
    nextId: z.number(),
    nodes: z.array(SerializedNodeSchema),
    edges: z.array(SerializedEdgeSchema),
});

export type SerializedGraph = z.input<typeof SerializedGraphSchema>;

export class Serializer {
    /**
     * Produce a plain JS object suitable for JSON.stringify containing
     * the information necessary to reconstruct the graph.
     *
     * - graph: the graph instance to serialize
     * - nodeRegistry: optional registry that maps node constructors to registration info
     */
    serializeGraph<T extends Node<Attribute>>(graph: Graph<T>, nodeRegistry: Registry<ConstructorType<T>>, typeRegistry: Registry<ConstructorType<ValueType>>): SerializedGraph {
        const nodes: SerializedNode[] = graph.nodes.map(node => {
            // use new API to get id from factory
            const nodeId = nodeRegistry.getId(node.constructor as ConstructorType<T>);
            if (!nodeId) {
                throw new Error(`Serializer.serializeGraph: node not registered: ${node.constructor.name}`);
            }

            const attributeRefs = node.getAttributeRefs();
            const assetRefs = node.getAssetRefs();

            const attributes: SerializedAttribute[] = node.attributes.map(attr => {
                return {
                    id: attr.id,
                    ioType: attr.ioType,
                    title: attr.title,
                    type: this.serializeType(attr.type, typeRegistry),
                    validTypes: (attr.validTypes ?? []).map((t: ValueType) => {
                        const tId = MaterialGraph.typeRegistry.getId(t.constructor as ConstructorType<MaterialValueType>);
                        if (!tId) {
                            throw new Error(`Serializer.serializeGraph: valid attribute type not registered: ${t.constructor.name}`);
                        }
                        return {
                            id: tId.toString(),
                            args: t.serialize()
                        };
                    }),
                    value: attr.type.serializeValue(attr.value),
                    isParameterizable: attr.isParameterizable,
                    isParameterized: attr.isParameterized,
                    parameterName: attr.parameterName,
                    isModifiable: attr.isModifiable,
                    fieldOnly: attr.fieldOnly
                }
            });

            return {
                id: node.id,
                nodeId: nodeId.toString(),
                name: node.name,
                position: node.widget.position.toArray(),
                alwaysOpen: node.widget.alwaysOpen,
                attributes,
                attributeRefs: attributeRefs.reduce((acc, ref) => {
                    acc[ref] = (node[ref as keyof typeof node] as Attribute | undefined)?.id;
                    return acc;
                }, {} as Record<string, number | undefined>),
                assetRefs: assetRefs.reduce((acc, ref) => {
                    const assetId = node[ref as keyof typeof node] as AssetID | undefined;
                    acc[ref] = assetId ? assetId.toString() : undefined;
                    return acc;
                }, {} as Record<string, string | undefined>),
            };
        });

        const edges: SerializedEdge[] = graph.edges.map(edge => ({
            fromAttributeId: edge.fromAttribute.id,
            toAttributeId: edge.toAttribute.id,
        }));

        return {
            version: 1,
            nextId: graph.nextId,
            nodes,
            edges,
        };
    }

    /**
     * Reconstruct the given target graph from a serialized object.
     * - raw: the raw (parsed) serialized graph JSON
     * - targetGraph: the graph instance to populate
     * - nodeRegistry: registry used to instantiate node classes
     * - typeRegistry: registry used to instantiate value types
     */
    async deserializeGraph<T extends Node<Attribute>>(raw: unknown, targetGraph: Graph<T>, nodeRegistry: Registry<ConstructorType<T>>, typeRegistry: Registry<ConstructorType<ValueType>>, attributeCtor: ConstructorType<NodeAttributeType<T>>): Promise<void> {
        const parsed = SerializedGraphSchema.parse(raw);

        targetGraph.clear();

        // Map from serialized attribute id -> actual attribute instance
        const attributeMap = new Map<number, NodeAttributeType<T>>();

        // Create nodes
        for (const nodeJSON of parsed.nodes) {
            const registration = nodeRegistry.getRegistrationById(nodeJSON.nodeId);
            if (!registration) {
                throw new Error(`Serializer.deserializeGraph: no node registration for id ${nodeJSON.nodeId}`);
            }

            const newNode = new (nodeRegistry.getById(nodeJSON.nodeId)!)({
                id: nodeJSON.id,
                graph: targetGraph,
                name: nodeJSON.name,
                ...((registration.info as any).withOptions ?? {})
            });

            if (!newNode) {
                throw new Error(`Serializer.deserializeGraph: failed to construct node for id ${String(nodeJSON.nodeId)}`);
            }

            targetGraph.addNode(newNode);

            newNode.attributes = [];
            newNode.widget.children = [];
            newNode.widget.alwaysOpen = nodeJSON.alwaysOpen ?? false;

            const headerWidgets = newNode.getHeaderWidgets();
            if (headerWidgets) {
                newNode.widget.children.push(...headerWidgets);
            }

            for (let i = 0; i < nodeJSON.attributes.length; i++) {
                const sAttr = nodeJSON.attributes[i]!;

                // Construct the ValueType for this attribute via registry
                const type = typeRegistry.getById(sAttr.type.id)!;
                const typeInstance = new type(...(type as any).deserialize(sAttr.type.args));
                if (!typeInstance) {
                    throw new Error(`Serializer.deserializeGraph: no type registration for id ${String(sAttr.type.id)}; skipping attribute ${sAttr.id}`);
                }


                // Instantiate any valid types provided in the serialized data
                const validTypesInstances = (sAttr.validTypes ?? []).map(
                    ({id, args}) => {
                        const type = typeRegistry.getById(id)!;
                        const typeInstance = new type(...(type as any).deserialize(args));

                        if (!typeInstance) {
                            throw new Error(`Serializer.deserializeGraph: no type registration for id ${String(id)}; skipping valid type for attribute ${sAttr.id}`);
                        }

                        return typeInstance;
                    }
                );

                const deserializedValue = typeInstance.deserializeValue(sAttr.value);

                const newAttr = new attributeCtor({
                    id: sAttr.id,
                    node: newNode,
                    ioType: sAttr.ioType,
                    type: typeInstance,
                    validTypes: validTypesInstances,
                    title: sAttr.title ?? undefined,
                    value: deserializedValue,
                    isParameterizable: sAttr.isParameterizable ?? false,
                    isModifiable: sAttr.isModifiable ?? true,
                    fieldOnly: sAttr.fieldOnly ?? false
                });

                // Restore parameterization flags
                newAttr.isParameterized = sAttr.isParameterized ?? false;
                newAttr.parameterName = sAttr.parameterName ?? undefined;
                newAttr.isParameterizable = sAttr.isParameterizable ?? false;

                // Add the attribute to the node (this also creates its widget)
                newNode.addAttribute(newAttr as any);

                // Update widget to reflect changed type/value
                newNode.updateAttributeWidget(newAttr as any);

                // Record mapping from serialized id -> attribute instance (used to rebuild edges)
                attributeMap.set(sAttr.id, newAttr as NodeAttributeType<T>);
            }

            // After adding all attributes, append footer widgets if any
            const footerWidgets = newNode.getFooterWidgets();
            if (footerWidgets) {
                newNode.widget.children.push(...footerWidgets);
            }

            const presentAttributes = [];
            for (const refName in nodeJSON.attributeRefs) {
                presentAttributes.push(refName);
                const attrId = nodeJSON.attributeRefs[refName];
                if (attrId) {
                    const attrInstance = attributeMap.get(attrId);
                    if (!attrInstance) {
                        throw `Serializer.deserializeGraph: missing attribute for ref ${refName} (id ${attrId}) on node ${nodeJSON.id}`;
                    }
                    (newNode as any)[refName] = attrInstance;
                }
                else {
                    (newNode as any)[refName] = undefined;
                }
            }

            for (const attr of newNode.getAttributeRefs()) {
                if (!presentAttributes.includes(attr)) {
                    (newNode as any)[attr] = undefined;
                }
            }

            const presentAssetRefs = [];
            for (const refName in nodeJSON.assetRefs) {
                presentAssetRefs.push(refName);
                const assetId = nodeJSON.assetRefs[refName];
                if (assetId) {
                    (newNode as any)[refName] = new AssetID(assetId);
                }
                else {
                    (newNode as any)[refName] = undefined;
                }
            }

            for (const ref of newNode.getAssetRefs()) {
                if (!presentAssetRefs.includes(ref)) {
                    (newNode as any)[ref] = undefined;
                }
            }


            newNode.attachAttributeEvents();

            newNode.widget.position = nodeJSON.position;
            newNode.name = nodeJSON.name ?? newNode.name;
            newNode.widget.title = newNode.name;

            await newNode.onDeserialize();
        }

        // Rebuild edges
        for (const e of parsed.edges) {
            const fromAttr = attributeMap.get(e.fromAttributeId);
            const toAttr = attributeMap.get(e.toAttributeId);

            if (!fromAttr || !toAttr) {
                console.warn(`Serializer.deserializeGraph: missing attribute(s) for edge ${e.fromAttributeId} -> ${e.toAttributeId}`);
                continue;
            }

            // Add the edge to the graph
            targetGraph.edges.push({
                fromNode: fromAttr.node as T,
                fromAttribute: fromAttr,
                toNode: toAttr.node as T,
                toAttribute: toAttr
            });

            // Refresh widgets
            fromAttr.node.updateAttributeWidget(fromAttr);
            toAttr.node.updateAttributeWidget(toAttr);
        }

        targetGraph.updateLinks();

        // Ensure nextId is set so future created ids won't collide
        targetGraph.nextId = parsed.nextId;
    }

    serializeType(type: ValueType, typeRegistry: Registry<ConstructorType<ValueType>>): SerializedType {
        const typeId = typeRegistry.getId(type.constructor as ConstructorType<AttributeValueType<NodeAttributeType<Node<Attribute>>>>);

        if (!typeId) {
            throw new Error(`Serializer.serializeType: type not registered: ${type.constructor.name}`);
        }

        return {
            id: typeId.toString(),
            args: type.serialize()
        };
    }
}
