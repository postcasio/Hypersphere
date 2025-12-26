import {EditorModal, type EditorModalOptions} from "../../../Modal";

export interface MaterialLibraryNewFunctionModalOptions extends Omit<EditorModalOptions, 'title'> {
    onConfirm: (functionName: string) => void;
    onCancel: () => void;
}

export class MaterialLibraryNewFunctionModal extends EditorModal {
    private readonly onConfirmCb: (functionName: string) => void;
    private readonly onCancelCb: () => void;

    private functionName: string = '';

    constructor(options: MaterialLibraryNewFunctionModalOptions) {
        super({
            ...options,
            title: 'Create Material Function'
        });

        this.onConfirmCb = options.onConfirm;
        this.onCancelCb = options.onCancel;

        // Ensure modal is shown.
        this.window.open = true;

        this.window.children.push(...[
            new UIText({text: 'Name'}),
            new UITextField({
                id: `${this.id}.FunctionName`,
                value: () => this.functionName,
                onChange: (value) => {
                    this.functionName = value;
                },
                width: 300
            }),
            new UIHorizontalContainer({
                children: [
                    new UIButton({
                        id: `${this.id}.Cancel`,
                        label: 'Cancel',
                        onClick: () => {
                            this.onCancelCb();
                            this.window.open = false;
                        }
                    }),
                    new UIButton({
                        id: `${this.id}.Confirm`,
                        label: 'Create',
                        onClick: () => {
                            this.onConfirmCb(this.functionName);
                            this.window.open = false;
                        }
                    })
                ]
            })
        ]);
    }
}
