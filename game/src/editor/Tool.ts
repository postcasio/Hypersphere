import type {Editor} from "./Editor";

export interface EditorToolOptions {
    title: string;
    editor: Editor;
    instance?: number;
}

export function getEditorToolIdString(tool: EditorTool, instance: number): string {
    return `Tools.${tool.constructor.name}[${instance}]`;
}

export class EditorTool {
    editor: Editor;
    id: string;
    instance: number;

    window: UIWindow;

    constructor(options: EditorToolOptions) {
        this.editor = options.editor;
        this.instance = options.instance ?? 0;
        this.id = getEditorToolIdString(this, this.instance);

        this.window = new UIWindow({
            title: options.title,
            id: new UIID(`${this.constructor.name}[${options.instance ?? 0}]`),
            windowClass: new UIWindowClass({
                classId: this.editor.dockingId,
                dockingAllowUnclassed: false
            }),
            noPadding: true
        });
    }

    onRender(): void {
        this.window.render();
    }

    onDestroy() {

    }
}