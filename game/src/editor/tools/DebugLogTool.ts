import {EditorTool, type EditorToolOptions} from "../Tool";


export class DebugLogTool extends EditorTool {
    logContainer: UIScrollableContainer;
    section: UISection;
    maxEntries: number = 100;
    autoScrollCheckbox: UICheckbox;

    constructor(options: EditorToolOptions) {
        super(options);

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
        this.section = new UISection();
        this.logContainer.children.push(this.section);
    }

    addEntry(entry: string) {
        this.section.children.push(new UIText({text: entry}));

        if (this.section.children.length > this.maxEntries) {
            this.section.children.shift();
        }

        if (this.autoScrollCheckbox.checked) {
            this.logContainer.scrollToBottom();
        }
    }
}