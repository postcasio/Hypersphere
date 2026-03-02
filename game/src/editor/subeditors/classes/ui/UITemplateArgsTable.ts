import type {ClassTemplateArgument} from "../../../../assets";
import type {ClassEditor} from "../ClassEditor";
import type {ValueType} from "../../../node-graph/ValueType";
import {UIGraphTypeSelectField} from "../../../ui/UIGraphTypeSelectField";
import {Hypergraph} from "../../../../hypergraph/Hypergraph";
import {anyType} from "../../../../hypergraph/types";
import type {HypergraphType} from "../../../../hypergraph/types/HypergraphType";
import type {ModalContainer} from "../../../Modal";

export interface UITemplateArgsTableOptions {
    /** Array to edit. Mutations are applied directly to this array and its items. */
    templateArgs: ClassTemplateArgument[];

    /** Modal container + other editor context needed by certain UI widgets. */
    editor: ClassEditor;

    /** Base for UI IDs: defaults to `Inspector.TemplateArguments`. */
    id?: string;

    /** Fired whenever something in the args changes (parent may react if needed). */
    onChange?: () => void;

    /** Optional scroll container height. Defaults to 120. */
    height?: number;

    /** Optional callback to copy template args from a parent source. */
    copyFromParent?: () => ClassTemplateArgument[] | undefined;

    modalContainer: ModalContainer;
}

/**
 * Renders and edits a class' template arguments.
 *
 * This is an imperative UI widget: it rebuilds its child tree when needed.
 * Provide `onChange` if the parent needs to react (save, validate, etc.).
 */
export class UITemplateArgsTable extends UIContainer {
    private readonly templateArgs: ClassTemplateArgument[];
    private readonly editor: ClassEditor;
    private readonly idPrefix: string;
    private readonly onChange?: () => void;
    private readonly height: number;
    private readonly copyFromParent?: () => ClassTemplateArgument[] | undefined;
    private readonly modalContainer: ModalContainer;

    constructor(options: UITemplateArgsTableOptions) {
        super({});

        this.templateArgs = options.templateArgs;
        this.editor = options.editor;
        this.idPrefix = options.id ?? "Inspector.TemplateArguments";
        this.onChange = options.onChange;
        this.height = options.height ?? 120;
        this.copyFromParent = options.copyFromParent;
        this.modalContainer = options.modalContainer;

        this.rebuild();
    }

    private emitChangeAndRebuild() {
        this.onChange?.();
        this.rebuild();
    }

    rebuild() {
        const templateArgs = this.templateArgs;
        const editor = this.editor;
        const id = this.idPrefix;

        this.children.length = 0;

        const allTypes = Hypergraph.typeRegistry.getRegistrations().map((r) => new (r.item)() as ValueType);

        console.log("All available types for template args:", allTypes);

        const table = new UITable({
            columns: [
                {heading: "Name", width: 100, flags: UITableColumnFlags.WidthFixed},
                {heading: "Extends", width: 0, flags: UITableColumnFlags.WidthStretch},
                {heading: "Default", width: 0, flags: UITableColumnFlags.WidthStretch}
            ]
        });

        for (let i = 0; i < templateArgs.length; i++) {
            const arg = templateArgs[i]!;

            const row = new UIRow();

            // Name cell
            const nameCell = new UICell();
            nameCell.children.push(
                new UITextField({
                    id: `${id}.${i}.name`,
                    value: () => arg.name,
                    onChange: (newName: string) => {
                        arg.name = newName;
                        this.onChange?.();
                    }
                })
            );
            row.children.push(nameCell);

            // Extends type cell
            const extendsCell = new UICell();
            extendsCell.children.push(
                new UIGraphTypeSelectField({
                    id: `${id}.${i}.extends`,
                    types: allTypes,
                    selectedType: arg.extendsType as ValueType | undefined,
                    onChange: (newType: ValueType) => {
                        arg.extendsType = newType as any;

                        // If the current default no longer satisfies the new extends constraint, clear it.
                        if (arg.defaultType && !arg.extendsType?.canAccept?.(arg.defaultType)) {
                            arg.defaultType = undefined;
                        }

                        // Default options depend on extendsType, so rebuild.
                        this.emitChangeAndRebuild();
                    },
                    onConfigure: () => {
                        this.emitChangeAndRebuild();
                    },
                    modalContainer: this.modalContainer,
                })
            );
            row.children.push(extendsCell);

            // Default type cell (filtered by extends type)
            const defaultCell = new UICell();
            const defaultOptions = Hypergraph.getTypesExtendingType(arg.extendsType);
            console.log(`Default options for template arg ${arg.name}:`, defaultOptions);
            console.log(`Extends type:`, arg.extendsType);
            defaultCell.children.push(
                new UIGraphTypeSelectField({
                    id: `${id}.${i}.default`,
                    types: defaultOptions,
                    selectedType: arg.defaultType as ValueType | undefined,
                    includeNoneOption: true,
                    onChange: (newType: ValueType) => {
                        arg.defaultType = newType as any;
                        this.onChange?.();
                    },
                    onConfigure: () => {
                        this.emitChangeAndRebuild();
                    },
                    modalContainer: editor
                })
            );
            row.children.push(defaultCell);

            table.children.push(row);
        }

        const scrollable = new UIScrollableContainer({
            height: this.height
        });
        scrollable.children.push(table);

        this.children.push(
            new UIButton({
                id: `${id}.Add`,
                label: UIIcon.Add,
                onClick: () => {
                    templateArgs.push({
                        name: `T${templateArgs.length}`,
                        extendsType: anyType(),
                        defaultType: undefined
                    });

                    this.emitChangeAndRebuild();
                }
            })
        );

        if (this.copyFromParent) {
            this.children.push(new UISameLine());

            this.children.push(
                new UIButton({
                    id: `${id}.CopyFromParent`,
                    label: "Copy from Parent",
                    onClick: () => {
                        const parentArgs = this.copyFromParent?.();
                        if (!parentArgs) return;

                        templateArgs.length = 0;
                        for (const arg of parentArgs) {
                            templateArgs.push({
                                name: arg.name,
                                extendsType: arg.extendsType.clone() as HypergraphType,
                                defaultType: arg.defaultType?.clone() as HypergraphType | undefined
                            });
                        }

                        this.emitChangeAndRebuild();
                    }
                })
            );
        }

        this.children.push(scrollable);
    }
}
