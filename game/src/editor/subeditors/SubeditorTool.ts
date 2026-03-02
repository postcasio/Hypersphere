import type {Asset} from "../../assets";
import type {Subeditor} from "./Subeditor";
import {EditorModal, type ModalContainer} from "../Modal";

export interface SubeditorToolOptions<T extends Subeditor<Asset>> {
    title?: string;
    subeditor: T;
    instance?: number;
    noPadding?: boolean;
}

export function getSubeditorToolIdString<T extends Subeditor<Asset>>(tool: SubeditorTool<T>, instance: number): string {
    return `${tool.subeditor.id}.Tools.${tool.constructor.name}[${instance}]`;
}

export class SubeditorTool<T extends Subeditor<Asset>> implements ModalContainer {
    subeditor: T;
    id: string;
    instance: number;

    window: UIWindow;

    constructor(options: SubeditorToolOptions<T>) {
        this.subeditor = options.subeditor;
        this.instance = options.instance ?? 0;
        this.id = getSubeditorToolIdString(this, this.instance);

        this.window = new UIWindow({
            title: options.title,
            id: new UIID(`${this.subeditor.constructor.name}.${this.constructor.name}[${options.instance ?? 0}].${this.subeditor.asset?.id}`),
            windowClass: new UIWindowClass({
                classId: this.subeditor.dockingId,
                dockingAllowUnclassed: false
            }),
            noPadding: options.noPadding ?? true
        });
    }

    addModal(modal: EditorModal): void {
        this.window.children.push(modal);
    }

    onDestroy() {

    }

    onRender(): void {
        this.window.render();

        this.window.children = this.window.children.filter(child => {
            if (child instanceof EditorModal) {
                return child.popup.open;
            }
            return true;
        });
    }
}