import type {Editor} from "./Editor";


export interface ModalContainer {
    addModal(modal: EditorModal): void;
}

export interface EditorModalOptions {
    title: string;
    container: ModalContainer;
    id: string;
}

/**
 * Base class for modal/popup-style windows that should always render last.
 */
export class EditorModal extends UIContainer implements ModalContainer {
    container: ModalContainer;

    id: string;

    popup: UIPopup;

    constructor(options: EditorModalOptions) {
        super();

        this.container = options.container;
        this.id = options.id;

        this.popup = new UIPopup({
            id: new UIID(`${this.id}.Popup`),
            modal: true,
            title: options.title,
        });
    }

    addModal(modal: EditorModal): void {
        this.popup.children.push(modal);
    }

    render(): void {
        this.popup.render();

        this.popup.children = this.popup.children.filter(child => {
            if (child instanceof EditorModal) {
                return child.popup.open;
            }

            return true;
        });
    }

    onDestroy() {

    }
}

