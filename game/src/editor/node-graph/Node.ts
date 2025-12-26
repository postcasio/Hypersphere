import type {Graph, GraphId, NodeAttributeType} from "./Graph";
import {type Attribute, AttributeIO} from "./Attribute";
import {AssetID} from "../../assets";

export interface NodeOptions<T extends Attribute> {
    id?: GraphId;
    graph: Graph<Node<T>>;
    attributes?: T[];
    name?: string;
    /**
     * If your header/footer factories need to set properties on `this`,
     * you must set `createChildren` to false and call `createChildren` manually
     */
    createChildren?: boolean;
    alwaysOpen?: boolean;
}


export abstract class Node<T extends Attribute> {
    id: GraphId;
    graph: Graph<Node<T>>;
    widget!: UINode;
    name: string = '';

    attributes: T[] = [];

    private attributeRefs: string[] = [];
    private assetIdRefs: string[] = [];

    protected constructor(options: NodeOptions<T>) {
        this.graph = options.graph;
        this.id = options.id ?? this.graph.createId();
        this.name = options.name ?? this.constructor.name;

        this.widget = new UINode({
            id: this.id,
            title: this.name,
            alwaysOpen: options.alwaysOpen ?? false,
            onClose: () => {
                this.graph.removeNode(this);
            }
        });

        if (options.createChildren !== false) {
            this.createChildren(options.attributes ?? []);
        }
    }

    createChildren(attributes: T[]) {
        const headerWidgets = this.getHeaderWidgets();
        if (headerWidgets) {
            this.widget.children.push(...headerWidgets)
        }

        if (attributes) {
            for (const attribute of attributes) {
                this.addAttribute(attribute);
            }
        }

        const footerWidgets = this.getFooterWidgets();
        if (footerWidgets) {
            this.widget.children.push(...footerWidgets)
        }
    }

    addAttribute(attribute: T): void {
        this.attributes.push(attribute);
        this.widget.children.push(attribute.createWidget());
    }

    removeAttribute(attribute: T): void {
        attribute.deleted = true;

        const index = this.attributes.indexOf(attribute);
        if (index !== -1) {
            this.attributes.splice(index, 1);
            this.widget.children.splice(this.widget.children.indexOf(attribute.widget), 1);
        }

        this.graph.removeInvalidEdges();
    }

    updateAttributeWidget(attribute: T) {
        const index = this.attributes.indexOf(attribute);
        if (index !== -1) {
            this.widget.children.splice(this.widget.children.indexOf(attribute.widget), 1, attribute.createWidget());
        }
    }

    abstract getHeaderWidgets(): UIWidget[] | null;

    abstract getFooterWidgets(): UIWidget[] | null;

    getInputAttributes(): T[] {
        return this.attributes.filter(attr => attr.ioType === AttributeIO.Input);
    }

    getOutputAttributes(): T[] {
        return this.attributes.filter(attr => attr.ioType === AttributeIO.Output);
    }

    canReceiveInput(attribute: T, fromAttribute: T): boolean {
        return attribute.canReceiveType(fromAttribute.type);
    }

    static serializeAttributeRef<T extends Node<Attribute>, U extends NodeAttributeType<T> | undefined>(_value: undefined, context: ClassFieldDecoratorContext<T, U>): (attribute: U) => U {
        context.addInitializer(function (this: T) {
            this.attributeRefs.push(context.name.toString());
        });

        return (attribute: U) => {
            return attribute;
        }
    }

    onDeserialize() {}

    getAttributeRefs() {
        return this.attributeRefs;
    }

    getAssetRefs() {
        return this.assetIdRefs;
    }

    attachAttributeEvents(): void {}

    setId(id: GraphId): void {
        this.id = id;
        this.widget.id = id;
    }

    attributeChanged(attribute: T) {
        this.graph.attributeChanged(attribute);
    }

    static serializeAssetID<T extends Node<Attribute>>(_value: undefined, context: ClassFieldDecoratorContext<T, AssetID>): (assetId: AssetID) => AssetID {
        context.addInitializer(function (this: T) {
            this.assetIdRefs.push(context.name.toString());
        });

        return (assetId: AssetID) => {
            return assetId;
        }       
    }
}