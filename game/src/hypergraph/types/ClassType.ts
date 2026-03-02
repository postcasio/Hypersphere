import {HypergraphType} from "./HypergraphType";
import {Value} from "../../editor/node-graph/Value";
import {type ValueType} from "../../editor/node-graph/ValueType";
import {Color} from "../../Color";
import {AssetID, type AssetRef, Class, type ClassTemplateArgument, formatTemplateArg} from "../../assets";
import {deserializeType, SerializedTypeSchema, serializeType} from "../../editor/node-graph/Serializer";
import {Hypergraph} from "../Hypergraph";
import z from "zod";
import {game} from "../../main";
import type {GraphTypeConfigurationModalInfo} from "../../editor/node-graph/GraphTypeConfigurationModal";
import {UIClassField} from "../../editor/ui/UIClassField";
import type {UIPropertyListNode} from "../../editor/ui/types";
import {UIGraphTypeSelectField} from "../../editor/ui/UIGraphTypeSelectField";
import type {ModalContainer} from "../../editor/Modal";

const SerializedClassTypeSchema = z.object({
    classAssetID: z.string().optional(),
    templateArgs: z.array(SerializedTypeSchema)
})

export interface ClassTypeOptions {
    classAsset?: AssetRef<Class>;
    templateArgs?: HypergraphType[];
}

export function formatClassTypeName(classAsset?: AssetRef<Class>, templateValues?: HypergraphType[]): string {
    let name = classAsset ? classAsset.asset!.formatTypeName(templateValues) : 'Class';

    if (templateValues && templateValues.length > 0) {
        const templateArgNames = templateValues.map(arg => arg.name).join(', ');
        name += `<${templateArgNames}>`;
    }

    return name;
}

export function withDefaultTemplateArguments(templateArgs: HypergraphType[] | undefined, classTemplateArguments: ClassTemplateArgument[]): HypergraphType[] {
    const args: HypergraphType[] = [];

    for (let i = 0; i < classTemplateArguments.length; i++) {
        const classTemplateArg = classTemplateArguments[i]!;
        const providedArg = templateArgs ? templateArgs[i] : undefined;

        if (providedArg) {
            args.push(providedArg);
        } else if (classTemplateArg.defaultType) {
            args.push(classTemplateArg.defaultType);
        } else {
            throw new Error(`Missing template argument for '${classTemplateArg.name}' and no default type is specified.`);
        }
    }

    return args;
}

export function formatAvailableDefaultTemplateArguments(templateArgs: HypergraphType[] | undefined, classTemplateArguments: ClassTemplateArgument[]): string[] {
    const res: string[] = [];

    for (let i = 0; i < classTemplateArguments.length; i++) {
        const classTemplateArg = classTemplateArguments[i]!;
        const providedArg = templateArgs ? templateArgs[i] : undefined;

        const extendsNonAny = (classTemplateArg.extendsType && !classTemplateArg.extendsType.isAny);
        const defaultNonAny = (classTemplateArg.defaultType && !classTemplateArg.defaultType.isAny);

        if (providedArg) {
            res.push(providedArg.name);
        } else if (extendsNonAny || defaultNonAny) {
            res.push(`${classTemplateArg.name}${extendsNonAny ? ` extends ${classTemplateArg.extendsType.name}` : ''}${defaultNonAny ? ` = ${classTemplateArg.defaultType!.name}` : ''}`);
        } else {
            res.push(classTemplateArg.name);
        }
    }

    return res;
}

@Hypergraph.typeRegistry.register({
    name: 'Class',
    category: 'Core',
    id: new AssetID('e75d7d03-bf5f-4be5-aec4-6a21a553cf64')
})
export class ClassType extends HypergraphType<void> {
    classAsset?: AssetRef<Class>;
    templateArgs: HypergraphType[];

    constructor(options?: ClassTypeOptions) {
        const classAsset = options?.classAsset;
        const templateArgs = options?.templateArgs;

        super({
            name: classAsset ? formatClassTypeName(classAsset, templateArgs) : 'Class',
            fieldClass: undefined,
            pinColor: Color.BLUE
        });

        this.classAsset = classAsset;
        this.templateArgs = templateArgs ?? [];
    }

    serialize(): z.input<typeof SerializedClassTypeSchema> {
        return {
            classAssetID: this.classAsset?.id.toString(),
            templateArgs: this.templateArgs.map(arg => {
                return serializeType(arg, Hypergraph.typeRegistry)
            })
        }
    }

    static async deserialize(data: unknown): Promise<any[]> {
        const parsed = SerializedClassTypeSchema.parse(data);

        return [{
            classAsset: await game.library.loadAsset(Class, new AssetID(parsed.classAssetID!)),
            templateArgs: await Promise.all(parsed.templateArgs.map(async (argData) => {
                return deserializeType(argData, Hypergraph.typeRegistry);
            }))
        }];
    }

    deserializeValue(data: unknown): Value<ClassType> {
        return new Value({type: this as ClassType, data: data as void});
    }

    getDefaultValue(): void {

    }

    getter(value: Value<ValueType<void>>): (() => void) | void {
        return () => value.data;
    }

    serializeValue(value: Value<ValueType<void>>): void {
        return value.data;
    }

    clone() {
        return new ClassType({classAsset: this.classAsset});
    }

    equalsStrict(other: ValueType): boolean {
        if (other instanceof ClassType) {
            if (!this.classAsset && !other.classAsset) {
                return true;
            }
            if (this.classAsset && other.classAsset) {
                return this.classAsset.id.equals(other.classAsset.id);
            }
        }

        return false;
    }

    canAccept(other: ValueType): boolean {
        if (other instanceof ClassType) {
            if (this.classAsset && other.classAsset) {
                if (other.classAsset.asset!.isInstanceOf(this.classAsset.asset!)) {
                    const args = withDefaultTemplateArguments(other.templateArgs, this.classAsset.asset!.templateArgs);

                    for (let i = 0; i < args.length; i++) {
                        const thisArg = this.templateArgs[i]!;
                        const otherArg = args[i]!;

                        if (!thisArg.canAccept(otherArg)) {
                            return false;
                        }
                    }

                    return true;
                }
            }

            return true;
        }

        return false;
    }

    getConfigurationModal(id: string, container: ModalContainer): GraphTypeConfigurationModalInfo | null {
        const editor = game.editor;
        if (!editor) return null;

        // Ensure hierarchy exists for class selection popup.
        // (UIClassField's popup reads from editor.classHierarchy.getRoots() synchronously.)
        (async () => {
            await editor.classHierarchy.rebuild(editor.library);
        })();

        const root = new UIPropertyList({
            id: new UIID(`${id}.GraphTypeConfig.ClassType`),
            heading: '',
            expanded: true,
        });

        const classItem = new UIPropertyItem({
            id: new UIID(`${id}.GraphTypeConfig.ClassType.class.item`),
            label: '',
        });

        const classField = new UIClassField({
            id: `${id}.GraphTypeConfig.ClassType.class.field`,
            value: () => this.classAsset?.id ?? AssetID.Null,
            onChange: async (newId) => {
                // Keep changes local to the type instance (matches other config modals).
                // Reload asset ref so other code can rely on `.asset`.
                if (newId.equals?.(AssetID.Null) ?? newId.toString() === AssetID.Null.toString()) {
                    this.classAsset = undefined;
                } else {
                    this.classAsset = await game.library.loadAsset(Class, newId);
                }

                // Rebuild children for template args, providing the parent list so items
                // can replace themselves on change without rebuilding the whole list.
                templateArgsList.children = this.getTemplateArgsList(id, container, templateArgsList);

                this.name = formatClassTypeName(this.classAsset, this.templateArgs);
            },
        });

        classItem.children.push(classField);

        const templateArgsList = new UIPropertyList({
            id: new UIID(`${id}.GraphTypeConfig.ClassType.templateArgs`),
            heading: 'Template Arguments',
            expanded: true,
            children: []
        });

        // Populate children after construction so child items can receive a reference
        // to the parent list and replace themselves when their value changes.
        templateArgsList.children = this.getTemplateArgsList(id, container, templateArgsList);


        root.children.push(classItem);
        root.children.push(templateArgsList);

        console.log(root);

        return {
            contents: root,
            onConfirm: () => {
                // For now just refresh the display name.
                this.name = formatClassTypeName(this.classAsset, this.templateArgs);
            }
        };
    }

    getTemplateArgsList(id: string, container: ModalContainer, parentList?: any): UIPropertyListNode[] {
        const list = [];
        // Seed template args list from current selected class.
        const templateCount = this.classAsset?.asset?.templateArgs?.length ?? 0;
        for (let i = 0; i < templateCount; i++) {
            list.push(this.createTemplateArgItem(i, id, container, parentList));
        }

        return list;
    }

    createTemplateArgItem(i: number, id: string, container: ModalContainer, parentList?: any): UIPropertyItem {
        const arg = this.classAsset!.asset!.templateArgs[i]!;
        const options = Hypergraph.getTypesMatchingTemplateArg(arg);

        return new UIPropertyItem({
            id: new UIID(`${id}.GraphTypeConfig.ClassType.templateArg.${i}`),
            label: formatTemplateArg(arg),
            children: [new UIGraphTypeSelectField({
                id: `${id}.GraphTypeConfig.ClassType.templateArg.${i}.select.${arg.name}`,
                types: options as ValueType[],
                width: 200,
                selectedType: this.templateArgs[i] as ValueType | undefined,
                onChange: (newValue) => {
                    // Update the stored template arg value on the type.
                    this.templateArgs[i] = newValue.clone() as HypergraphType;
                    this.name = formatClassTypeName(this.classAsset, this.templateArgs);

                    // If we have a parent list reference, replace this item with a fresh
                    // one so nested UI state is rebuilt to reflect the new selection.
                    if (parentList) {
                        parentList.children[i] = this.createTemplateArgItem(i, id, container, parentList);
                    }
                },
                onConfigure: () => {
                    // Type may have been mutated by configuration modal.
                    this.name = formatClassTypeName(this.classAsset, this.templateArgs);
                },
                modalContainer: container
            })]
        });
    }

    getExtendedType(baseType: HypergraphType): HypergraphType | null {
        if (!(baseType instanceof ClassType)) {
            return super.getExtendedType(baseType);
        }

        return baseType.clone() as HypergraphType;
    }
}

export function

classType(classAsset?: AssetRef<Class>, templateArgs?: HypergraphType[]): ClassType {
    return new ClassType({classAsset, templateArgs});
}