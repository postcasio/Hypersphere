import type {Subeditor} from "../../Subeditor";
import {AssetID, Class, type ClassMethod, type ClassProperty} from "../../../../assets";
import type {ClassEditor} from "../ClassEditor";
import {SubeditorTool, type SubeditorToolOptions} from "../../SubeditorTool";
import {UITemplateArgsTable} from "../ui/UITemplateArgsTable";
import {UIClassField} from "../../../ui/UIClassField";
import {UIGraphTypeSelectField} from "../../../ui/UIGraphTypeSelectField";
import {ClassType} from "../../../../hypergraph/types";
import {game} from "../../../../main";

export type InheritedMember<T> = {
    /** The name used to de-dupe. */
    name: string;
    /** The ancestor class that defines this member. */
    owner: Class;
    /** The concrete member object from the owner. */
    member: T;
};

function collectUniqueInheritedMethods(asset: Class): InheritedMember<ClassMethod>[] {
    // Collect methods from ancestors, skipping any name already defined by a derived class.
    const defined = new Set(asset.methods?.map((m) => m.name) ?? []);
    const out: InheritedMember<ClassMethod>[] = [];

    // Note: parent assets are already loaded by the ClassLoader; we can do a sync walk.
    const seenParents = new Set<string>();
    let cur: Class | undefined = asset;
    while (cur) {
        const parent: Class | undefined = cur.parent?.asset;
        if (!parent) break;

        const key = (parent as any).id?.toString?.() ?? parent.name;
        if (seenParents.has(key)) break;
        seenParents.add(key);

        for (const m of parent.methods ?? []) {
            if (defined.has(m.name)) continue;
            defined.add(m.name);
            out.push({name: m.name, owner: parent, member: m});
        }

        cur = parent;
    }

    return out;
}

function collectUniqueInheritedProperties(asset: Class): InheritedMember<ClassProperty>[] {
    // Collect properties from ancestors, skipping any name already defined by a derived class.
    const defined = new Set(asset.properties?.map((p) => p.name) ?? []);
    const out: InheritedMember<ClassProperty>[] = [];

    const seenParents = new Set<string>();
    let cur: Class | undefined = asset;
    while (cur) {
        const parent: Class | undefined = cur.parent?.asset;
        if (!parent) break;

        const key = (parent as any).id?.toString?.() ?? parent.name;
        if (seenParents.has(key)) break;
        seenParents.add(key);

        for (const p of parent.properties ?? []) {
            if (defined.has(p.name)) continue;
            defined.add(p.name);
            out.push({name: p.name, owner: parent, member: p});
        }

        cur = parent;
    }

    return out;
}

export interface ClassExplorerToolOptions extends SubeditorToolOptions<Subeditor<Class>> {
    heading?: string;
}

/**
 * Class explorer/inspector UI.
 *
 * - Doesn’t accept an arbitrary target.
 * - Always renders based on `this.editor.asset`.
 * - Call `update()` after mutations.
 */
export class ClassExplorerTool extends SubeditorTool<Subeditor<Class>> {
    heading?: string;
    container: UIScrollableContainer;

    /** Fired when the user clicks the Methods "add" button. */
    onMethodAddClick?: () => void;

    /** Fired when the user clicks the Properties "add" button. */
    onPropertyAddClick?: () => void;

    /** Fired when the user clicks an inherited method's "Override" button. */
    onOverrideMethod?: (inherited: InheritedMember<ClassMethod>) => void;

    /** Fired when the user clicks an inherited property's "Override" button. */
    onOverrideProperty?: (inherited: InheritedMember<ClassProperty>) => void;

    constructor(options: ClassExplorerToolOptions) {
        super(options);
        this.heading = options.heading;

        this.container = new UIScrollableContainer({});
        this.window.children.push(this.container);
    }

    private get editor(): ClassEditor {
        return this.subeditor as unknown as ClassEditor;
    }

    /** Rebuild the explorer UI from the current `editor.asset` state. */
    update() {
        const editor = this.editor;
        const asset = editor.asset;

        this.container.children.length = 0;

        const containerList = new UIPropertyList({
            id: new UIID(`${this.id}.ContainerList`),
            expanded: true
        });

        // Parent section (explicit)
        const parentList = new UIPropertyList({
            id: new UIID('Inspector.Parent'),
            heading: 'Parent',
            expanded: true
        });

        const parentClassItem = new UIPropertyItem({
            id: new UIID('Inspector.Parent.Class'),
            label: 'Class'
        });

        parentClassItem.children.push(new UIClassField({
            id: 'Inspector.Parent.Class.Field',
            value: () => asset.parent?.id ?? AssetID.Null,
            onChange: async (newId: AssetID) => {
                // UIClassField always loads the asset internally; we still need the AssetRef on the Class.
                if ((newId.equals?.(AssetID.Null) ?? newId.toString() === AssetID.Null.toString())) {
                    asset.parent = undefined;
                    asset.parentType = undefined;
                } else {
                    asset.parent = await game.library.loadAsset(Class, newId);
                    // Default parentType should track parent unless user sets something more complex later.
                    asset.parentType = new ClassType({classAsset: asset.parent});
                }

                // Rebuild so the Type field gets regenerated with the new single-option list.
                this.update();
            },
            width: 220
        }));

        parentList.children.push(parentClassItem);

        const parentTypeItem = new UIPropertyItem({
            id: new UIID('Inspector.Parent.Type'),
            label: 'Type'
        });

        const parentTypeOption = asset.parent ? new ClassType({classAsset: asset.parent}) : undefined;

        parentTypeItem.children.push(new UIGraphTypeSelectField({
            id: 'Inspector.Parent.Type.Field',
            types: parentTypeOption ? [parentTypeOption] : [],
            selectedType: asset.getEffectiveParentType(),
            canChangeType: false,
            modalContainer: this,
            width: 200,
            onChange: (newType) => {
                console.log('Selected new parent type:', newType);
                asset.parentType = newType as any;
            },
            showConfigureButton: true,
        }));

        parentList.children.push(parentTypeItem);
        containerList.children.push(parentList);

        // Template Arguments section
        const templateArgsList = new UIPropertyItem({
            id: new UIID("Inspector.TemplateArguments"),
            label: "Template Arguments"
        });

        templateArgsList.children.push(
            new UITemplateArgsTable({
                templateArgs: asset.templateArgs,
                editor,
                modalContainer: this,
                id: "Inspector.TemplateArguments",
                onChange: () => {

                },
                copyFromParent: () => asset.parent?.asset?.templateArgs,
                height: 120
            })
        );

        containerList.children.push(templateArgsList);

        // Methods section
        const methodsList = new UIPropertyList({
            id: new UIID("Inspector.Methods"),
            heading: "Methods",
            expanded: true,
            fieldWidget: new UIButton({
                id: "Inspector.Methods.AddMethod",
                label: UIIcon.Add,
                onClick: () => {
                    this.onMethodAddClick?.();
                }
            })
        });

        const methodData = editor.methodData ?? [];

        for (let i = 0; i < (asset.methods?.length ?? 0); i++) {
            const method = asset.methods[i]!;
            const data = methodData[i];

            const args = method.arguments.map((a) => `${a.name}: ${a.type.name}`).join(', ') ?? '';
            const ret = method.returnType.name;

            const item = new UIPropertyItem({
                id: new UIID(`Inspector.Methods.${method.name}`),
                label: method.name,
                selectable: true,
                selected: () => editor.selectedMethodName === method.name,
                onSelect: async (selected: boolean) => {
                    if (!selected) return;
                    const toLoad =
                        data ??
                        (editor.methodData ?? []).find((m: any) => m.name === method.name) ??
                        ({
                            name: method.name,
                            returnType: undefined as any,
                            arguments: []
                        } as any);

                    await editor.loadMethod(toLoad as any);
                }
            });

            item.children.push(new UIText({text: `(${args}) -> ${ret}`}));
            methodsList.children.push(item);
        }

        if ((asset.methods?.length ?? 0) === 0) {
            methodsList.children.push(new UIPropertyItem({
                id: new UIID('Inspector.Methods.Empty'),
                label: '(no methods)'
            }));
        }

        containerList.children.push(methodsList);

        // Properties section
        const propertiesList = new UIPropertyList({
            id: new UIID('Inspector.Properties'),
            heading: 'Properties',
            expanded: true,
            fieldWidget: new UIButton({
                id: 'Inspector.Properties.AddProperty',
                label: UIIcon.Add,
                onClick: () => {
                    this.onPropertyAddClick?.();
                }
            })
        });

        const propertyData = editor.propertyData ?? [];
        const selectedPropertyName = (editor as any).selectedPropertyName as string | undefined;

        for (let i = 0; i < (asset.properties?.length ?? 0); i++) {
            const prop = asset.properties[i]!;
            const data = propertyData[i];

            const type = prop.type.name;

            const item = new UIPropertyItem({
                id: new UIID(`Inspector.Properties.${prop.name}`),
                label: prop.name,
                selectable: true,
                selected: () => ((editor as any).selectedPropertyName ?? selectedPropertyName) === prop.name,
                onSelect: async (selected: boolean) => {
                    if (!selected) return;
                    (editor as any).selectedPropertyName = prop.name;

                    const toLoad =
                        data ??
                        (editor.propertyData ?? []).find((p: any) => p.name === prop.name) ??
                        ({
                            name: prop.name,
                            type: undefined as any,
                            initialValue: undefined
                        } as any);

                    await editor.loadProperty(toLoad as any);
                }
            });

            item.children.push(new UIText({text: type}));
            propertiesList.children.push(item);
        }

        if ((asset.properties?.length ?? 0) === 0) {
            propertiesList.children.push(new UIPropertyItem({
                id: new UIID('Inspector.Properties.Empty'),
                label: '(no properties)'
            }));
        }

        containerList.children.push(propertiesList);

        // Inherited Methods section (read-only)
        const inheritedMethodsList = new UIPropertyList({
            id: new UIID('Inspector.Methods.Inherited'),
            heading: 'Inherited Methods',
            expanded: false
        });

        const inheritedMethods = collectUniqueInheritedMethods(asset);
        for (const inherited of inheritedMethods) {
            const {name, owner, member} = inherited;
            const args = member.arguments.map((a) => `${a.name}: ${a.type.name}`).join(', ') ?? '';
            const ret = member.returnType.name;

            const item = new UIPropertyItem({
                id: new UIID(`Inspector.Methods.Inherited.${owner.name}.${name}`),
                label: `${owner.name}::${name}`,
                selectable: true,
                selected: () => editor.selectedMethodName === name,
                onSelect: async (selected: boolean) => {
                    if (!selected) return;

                    const toLoad =
                        (editor.methodData ?? []).find((m: any) => m.name === name) ??
                        ({
                            name,
                            returnType: undefined as any,
                            arguments: []
                        } as any);

                    await editor.loadMethod(toLoad as any);
                }
            } as any);

            item.children.push(new UIText({text: `(${args}) -> ${ret}`}));
            item.children.push(new UISameLine());
            item.children.push(new UIButton({
                id: `Inspector.Methods.Inherited.${owner.name}.${name}.Override`,
                label: 'Override',
                onClick: () => this.onOverrideMethod?.(inherited)
            }));
            inheritedMethodsList.children.push(item);
        }

        if (inheritedMethods.length === 0) {
            inheritedMethodsList.children.push(new UIPropertyItem({
                id: new UIID('Inspector.Methods.Inherited.Empty'),
                label: '(none)'
            }));
        }

        containerList.children.push(inheritedMethodsList);

        // Inherited Properties section (read-only)
        const inheritedPropertiesList = new UIPropertyList({
            id: new UIID('Inspector.Properties.Inherited'),
            heading: 'Inherited Properties',
            expanded: false
        });

        const inheritedProperties = collectUniqueInheritedProperties(asset);
        for (const inherited of inheritedProperties) {
            const {name, owner, member} = inherited;
            const type = member.type.name;

            const item = new UIPropertyItem({
                id: new UIID(`Inspector.Properties.Inherited.${owner.name}.${name}`),
                label: `${owner.name}::${name}`,
                selectable: true,
                selected: () => ((editor as any).selectedPropertyName ?? selectedPropertyName) === name,
                onSelect: async (selected: boolean) => {
                    if (!selected) return;
                    (editor as any).selectedPropertyName = name;

                    const toLoad =
                        (editor.propertyData ?? []).find((p: any) => p.name === name) ??
                        ({
                            name,
                            type: undefined as any,
                            initialValue: undefined
                        } as any);

                    await editor.loadProperty(toLoad as any);
                }
            } as any);

            item.children.push(new UIText({text: type}));
            item.children.push(new UISameLine());
            item.children.push(new UIButton({
                id: `Inspector.Properties.Inherited.${owner.name}.${name}.Override`,
                label: 'Override',
                onClick: () => this.onOverrideProperty?.(inherited)
            }));
            inheritedPropertiesList.children.push(item);
        }

        if (inheritedProperties.length === 0) {
            inheritedPropertiesList.children.push(new UIPropertyItem({
                id: new UIID('Inspector.Properties.Inherited.Empty'),
                label: '(none)'
            }));
        }

        containerList.children.push(inheritedPropertiesList);

        this.container.children.push(containerList);
    }
}
