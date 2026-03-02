import {EditorTool} from "../Tool";
import type {Editor} from "../Editor";
import {game} from "../../main";
import {inspectPropertyList} from "../ui/inspectPropertyList";

export interface ConsoleToolOptions {
    editor: Editor;
}

export class ConsoleTool extends EditorTool {
    logContainer: UIScrollableContainer;
    maxEntries: number = 100;
    autoScrollCheckbox: UICheckbox;

    private readonly commandField: UITextField;
    private commandText: string = '';

    constructor(options: ConsoleToolOptions) {
        super({...options, title: 'Console'});

        this.logContainer = new UIScrollableContainer();

        const toolbar = new UIToolbar();
        toolbar.children.push(new UIButton({
            id: 'clear-log-button',
            label: 'Clear Log',
            onClick: () => {
                this.logContainer.children = [];
            }
        }));

        this.autoScrollCheckbox = new UICheckbox({
            id: 'auto-scroll-checkbox',
            label: 'Auto Scroll',
            checked: true,
            onChange: (checked) => {
                if (checked) {
                    this.logContainer.scrollToBottom();
                }
            }
        });

        toolbar.children.push(this.autoScrollCheckbox);

        this.window.children.push(toolbar);
        this.window.children.push(this.logContainer);

        this.commandField = new UITextField({
            id: 'console-command-input',
            value: () => this.commandText,
            onChange: (value) => {
                this.commandText = value;
            },
            onEnter: () => {
                const code = this.commandText.trim();
                if (!code) return;

                // Log command first so it reads like a REPL.
                this.addEntry(`> ${code}`);

                try {
                    // eslint-disable-next-line no-eval
                    const result = new Function("game", "editor", `return ${code}`)(game, this.editor);
                    this.addEntry(result);
                } catch (e: any) {
                    const message = e?.stack ?? e?.message ?? String(e);
                    this.addEntry(`Error: ${message}`);
                } finally {
                    this.commandText = '';
                }
            }
        });

        this.window.children.push(this.commandField);
    }

    addEntry(...args: unknown[]) {
        const row = new UIHorizontalContainer();

        // Treat an empty call as a blank line.
        if (args.length === 0) {
            row.children.push(new UIText({text: ''}));
        }

        for (let i = 0; i < args.length; i++) {
            const arg = args[i];

            // Objects (but not null) get an expandable inspector.
            if ((typeof arg === 'object' && arg !== null) || typeof arg === 'function') {
                const node = inspectPropertyList(arg, {
                    id: `console.entry.${this.logContainer.children.length}.${i}`,
                    heading: 'Value'
                });

                // If inspectPropertyList returned a UIPropertyItem, wrap it in a UIPropertyList
                // whose fieldWidget is the value's toString(). Leave UIPropertyList results as-is.
                if (typeof UIPropertyItem !== 'undefined' && node instanceof UIPropertyItem) {
                    // Obtain a safe toString of the value.
                    let fieldText: string;
                    try {
                        const s = (arg as any)?.toString?.();
                        fieldText = (typeof s === 'string') ? s : String(arg);
                    } catch {
                        fieldText = String(arg);
                    }

                    const wrapper = new UIPropertyList({
                        id: new UIID(`console.entry.${this.logContainer.children.length}.${i}.wrapper`),
                        heading: 'Value',
                        inline: true,
                        fieldWidget: new UIText({text: fieldText}),
                        children: [node]
                    });

                    row.children.push(wrapper);
                } else {
                    row.children.push(node as any);
                }
            } else {
                row.children.push(new UIText({text: String(arg)}));
            }
        }

        this.logContainer.children.push(row);

        if (this.logContainer.children.length > this.maxEntries) {
            this.logContainer.children.shift();
        }

        if (this.autoScrollCheckbox.checked) {
            this.logContainer.scrollToBottom();
        }
    }

    onRender() {
        this.logContainer.height = this.window.extent.y - 76;
        super.onRender();
    }
}