import type {Editor} from "./Editor";

export interface EditorModalOptions {
    title: string;
    editor: Editor;
    instance?: number;
}

export function getEditorModalIdString(modal: EditorModal, instance: number): string {
    return `Modals.${modal.constructor.name}[${instance}]`;
}

/**
 * Base class for modal/popup-style windows that should always render last.
 */
export class EditorModal {
    editor: Editor;
    id: string;
    instance: number;

    window: UIWindow;

    constructor(options: EditorModalOptions) {
        this.editor = options.editor;
        this.instance = options.instance ?? 0;
        this.id = getEditorModalIdString(this, this.instance);

        // NOTE: We don't (yet) enforce specific window flags here;
        // subclasses can configure their window as needed.
        this.window = new UIWindow({
            title: options.title,
            id: new UIID(`${this.constructor.name}[${this.instance}]`),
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

