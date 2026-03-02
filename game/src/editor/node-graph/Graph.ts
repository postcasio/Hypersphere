import type {Node} from "./Node";
import {type Attribute, AttributeIO, type AttributeValueType} from "./Attribute";
import {GraphTypeConfigurationModal} from "./GraphTypeConfigurationModal";
import type {Editor} from "../Editor";
import {game} from "../../main";
import type {ValueType} from "./ValueType";
import type {ModalContainer} from "../Modal";

export type GraphId = number;

export type NodeAttributeType<T extends Node<Attribute>> = T extends Node<infer U> ? U : never;

export interface Edge<T extends Node<Attribute>> {
    fromNode: T;
    fromAttribute: NodeAttributeType<T>;
    toNode: T;
    toAttribute: NodeAttributeType<T>;
}

export interface GraphOptions<T extends Attribute> {
    id?: string;
    onAttributeChange?: (attribute: T) => void;
    onLinkCreated?: (fromAttribute: T, toAttribute: T) => void;
    onLinkDestroyed?: (fromAttribute: T, toAttribute: T) => void;
    onLinkStarted?: (fromAttribute: T) => void;
    container: ModalContainer;
}

export abstract class Graph<T extends Node<Attribute>> {
    container: ModalContainer;


    widget: UINodeEditor;

    nodes: T[] = [];
    edges: Edge<T>[] = [];

    nextId: GraphId = 1;

    defaultFieldWidth = 220;

    onAttributeChange?: (attribute: NodeAttributeType<T>) => void;
    onLinkCreated?: (fromAttribute: NodeAttributeType<T>, toAttribute: NodeAttributeType<T>) => void;
    onLinkDestroyed?: (fromAttribute: NodeAttributeType<T>, toAttribute: NodeAttributeType<T>) => void;
    onLinkStarted?: (fromAttribute: NodeAttributeType<T>) => void;

    createId(): GraphId {
        return this.nextId++;
    }

    protected constructor(options: GraphOptions<NodeAttributeType<T>>) {
        this.container = options.container;
        this.widget = new UINodeEditor({
            id: options?.id ?? 'NodeGraph',
            onLinkCreated: (firstAttributeId, secondAttributeId) => {
                this.handleLinkCreated(firstAttributeId, secondAttributeId);
                this.onLinkCreated?.(this.findAttribute(firstAttributeId)!, this.findAttribute(secondAttributeId)!);
            },
            onLinkDestroyed: (linkIndex: number) => {
                this.handleLinkDestroyed(linkIndex);
                const link = this.edges[linkIndex];
                if (link) {
                    this.onLinkDestroyed?.(link.fromAttribute, link.toAttribute);
                }
            },
            onLinkStarted: (firstAttribute: number) => {
                this.handleLinkStarted(firstAttribute);
                const attribute = this.findAttribute(firstAttribute);
                if (attribute) {
                    this.onLinkStarted?.(attribute);
                }
            },
            contextMenu: this.createContextMenu()
        });

        this.onAttributeChange = options?.onAttributeChange;
        this.onLinkCreated = options?.onLinkCreated;
        this.onLinkDestroyed = options?.onLinkDestroyed;
        this.onLinkStarted = options?.onLinkStarted;

    }

    protected createContextMenu(): UIMenu | undefined {
        return;
    }

    private handleLinkDestroyed(linkIndex: number) {
        const link = this.edges[linkIndex];

        if (!link) {
            return;
        }

        this.removeEdge(link);

        link.toNode.updateAttributeWidget(link.toAttribute);
        link.fromNode.updateAttributeWidget(link.fromAttribute);
    }

    private handleLinkStarted(firstAttributeId: GraphId) {
        const firstAttribute = this.findAttribute(firstAttributeId);

        if (!firstAttribute) {
            return;
        }

        this.widget.newLinkColor = firstAttribute.type.pinColor;
    }

    private handleLinkCreated(firstAttributeId: GraphId, secondAttributeId: GraphId) {
        const firstAttribute = this.findAttribute(firstAttributeId);
        const secondAttribute = this.findAttribute(secondAttributeId);

        if (!firstAttribute || !secondAttribute) {
            console.error('Could not find attributes for link creation');
            return;
        }

        const [fromAttribute, toAttribute] =
            (firstAttribute.ioType === AttributeIO.Input && secondAttribute.ioType === AttributeIO.Output)
                ? [secondAttribute, firstAttribute]
                : [firstAttribute, secondAttribute];

        if (toAttribute.node.canReceiveInput(toAttribute, fromAttribute)) {
            if (toAttribute.isConnected()) {
                const existingEdge = this.edges.find(edge => edge.toAttribute === toAttribute);
                if (existingEdge) {
                    this.removeEdge(existingEdge);
                }
            }

            if (!toAttribute.type.equalsStrict(fromAttribute.type)) {
                toAttribute.changeType(fromAttribute.type);
            }

            this.edges.push({
                fromNode: fromAttribute.node as T,
                fromAttribute: fromAttribute,
                toNode: toAttribute.node as T,
                toAttribute: toAttribute
            });

            fromAttribute.node.updateAttributeWidget(fromAttribute);
            toAttribute.node.updateAttributeWidget(toAttribute);

            this.updateLinks();
        } else {
            console.warn('Incompatible attribute types for link creation');
        }
    }

    findAttribute(attributeId: GraphId):
        NodeAttributeType<T> | undefined {
        for (const node of this.nodes) {
            for (const attribute of node.attributes) {
                if (attribute.id === attributeId) {
                    return attribute as NodeAttributeType<T>;
                }
            }
        }
    }

    addNode(node: T) {
        this.nodes.push(node);
        this.widget.children.push(node.widget);
    }

    addNodeConnectedFrom(node: T, attribute: NodeAttributeType<T>, fromNode: T, fromAttribute: NodeAttributeType<T>) {
        this.addNode(node);
        this.edges.push({
            fromNode,
            fromAttribute,
            toNode: node,
            toAttribute: attribute
        });

        this.updateLinks();
    }

    addNodeConnectedTo(node: T, attribute: NodeAttributeType<T>, toNode: T, toAttribute: NodeAttributeType<T>) {
        this.addNode(node);
        this.edges.push({fromNode: node, fromAttribute: attribute, toNode, toAttribute});

        this.updateLinks();
    }

    removeNode(node: T) {
        const index = this.nodes.indexOf(node);
        if (index !== -1) {
            this.nodes.splice(index, 1);
            this.widget.children.splice(this.widget.children.indexOf(node.widget), 1);
        }

        this.removeInvalidEdges();

        this.updateLinks();
    }

    removeEdge(edge: Edge<T>) {
        const index = this.edges.indexOf(edge);
        if (index !== -1) {
            this.edges.splice(index, 1);

            edge.fromNode.updateAttributeWidget(edge.fromAttribute);
            edge.toNode.updateAttributeWidget(edge.toAttribute);

            this.updateLinks();
        }
    }

    removeInvalidEdges() {
        const newEdges = [];
        const removedEdges = [];

        for (const edge of this.edges) {
            if (!edge.fromAttribute.deleted && !edge.toAttribute.deleted &&
                this.nodes.includes(edge.fromNode) && this.nodes.includes(edge.toNode) &&
                edge.toAttribute.type.canAccept(edge.fromAttribute.type)) {
                newEdges.push(edge);
            } else {
                console.log(`Removing invalid edge between nodes ${edge.fromNode.id} and ${edge.toNode.id}`);
                removedEdges.push(edge);
            }
        }

        this.edges = newEdges;

        for (const edge of removedEdges) {
            if (!edge.fromAttribute.deleted) {
                edge.fromNode.updateAttributeWidget(edge.fromAttribute);
            }
            if (!edge.toAttribute.deleted) {
                edge.toNode.updateAttributeWidget(edge.toAttribute);
            }
        }

        this.updateLinks();
    }

    updateLinks() {
        this.widget.links = this.edges.map(edge => {
            if (edge.fromAttribute.type.pinColor) {
                return [edge.fromAttribute.id, edge.toAttribute.id, edge.fromAttribute.type.pinColor];
            }

            return [edge.fromAttribute.id, edge.toAttribute.id];
        });
    }

    isAttributeConnected(attribute: NodeAttributeType<T>): boolean {
        return this.edges.some(edge =>
            edge.fromAttribute === attribute || edge.toAttribute === attribute
        );
    }

    getAttributeConnections(attribute: NodeAttributeType<T>): Edge<T>[] {
        return this.edges.filter(edge => edge.fromAttribute === attribute || edge.toAttribute === attribute);
    }

    clear() {
        this.nodes = [];
        this.edges = [];
        this.widget.children = [];
        this.widget.links = [];
        this.nextId = 1;
    }

    attributeChanged(attribute: NodeAttributeType<T>) {
        this.onAttributeChange?.(attribute);
    }

    isEmpty(): boolean {
        return this.nodes.length === 0;
    }

    // openTypeConfigurationModal(type: ValueType, id: string) {
    //     return new Promise<void>((resolve) => {
    //         const info = type.getConfigurationModal(id);
    //
    //         const modal = new GraphTypeConfigurationModal({
    //             container: this.container,
    //             id: `TypeConfigModal.${type.name}`,
    //             info: info ?? { contents: new UIText({ text: "No configurable options for this type." }) },
    //             onConfirm: () => {
    //                 resolve();
    //             },
    //             onCancel: () => {
    //                 resolve();
    //             }
    //         });
    //
    //         this.container.addModal(modal);
    //     });
    // }
}
