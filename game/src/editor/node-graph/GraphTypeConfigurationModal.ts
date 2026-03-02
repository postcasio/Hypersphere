import {EditorModal, type EditorModalOptions} from "../Modal";

export interface GraphTypeConfigurationModalOptions extends Omit<EditorModalOptions, "title"> {
    /** Main body contents of the modal (replaces the old class hierarchy view). */
    info?: GraphTypeConfigurationModalInfo;
    /** Called when the user confirms. */
    onConfirm: () => void;
    /** Called when the user cancels or closes the modal. */
    onCancel: () => void;
}

export interface GraphTypeConfigurationModalInfo {
    contents: UIWidget;
    onConfirm?: () => void;
    onCancel?: () => void;
}

export class GraphTypeConfigurationModal extends EditorModal {
    private readonly onConfirmCb: () => void;
    private readonly onCancelCb: () => void;

    info: GraphTypeConfigurationModalInfo;
    private confirmButton!: UIButton;
    private cancelButton!: UIButton;

    constructor(options: GraphTypeConfigurationModalOptions) {
        super({
            ...options,
            title: "Graph Type Configuration",
        });

        this.onConfirmCb = options.onConfirm;
        this.onCancelCb = options.onCancel;
        this.info = options.info || {
            contents: new UIContainer({}),
        };

        // Ensure modal is shown.
        this.popup.open = true;

        this.setInfo(this.info);
    }

    setInfo(info: GraphTypeConfigurationModalInfo) {
        this.info = info;

        // Rebuild popup contents
        this.popup.children.length = 0;

        this.confirmButton = new UIButton({
            id: `${this.id}.Confirm`,
            label: "Confirm",
            onClick: () => {
                this.onConfirmCb();
                this.info.onConfirm?.();
                this.popup.open = false;
            },
        });

        this.cancelButton = new UIButton({
            id: `${this.id}.Cancel`,
            label: "Cancel",
            onClick: () => {
                this.onCancelCb();
                this.info.onCancel?.();
                this.popup.open = false;
            },
        });

        this.popup.children.push(
            this.info.contents,
            new UIHorizontalContainer({
                children: [
                    this.cancelButton,
                    this.confirmButton,
                ],
            }),
        );
    }
}
