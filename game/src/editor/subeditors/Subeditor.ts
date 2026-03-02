import type {Asset} from "../../assets/Asset";
import type {SubeditorTool} from "./SubeditorTool";
import {EditorModal, type ModalContainer} from "../Modal";

export interface SubeditorOptions<T extends Asset> {
    asset: T;
    title: string;
}

export function getSubeditorIdString<T extends Asset>(subeditor: Subeditor<T>): string {
    return `${subeditor.constructor.name}[${subeditor.asset.id}]`;
}

export abstract class Subeditor<T extends Asset> implements ModalContainer {
    asset: T;

    id: string;

    rootWindow: UIWindow;
    windows: UIWindow[] = [];
    tools: SubeditorTool<Subeditor<T>>[] = [];

    dockingId: UIID;

    protected constructor(options: SubeditorOptions<T>) {
        this.asset = options.asset;
        this.id = getSubeditorIdString(this);
        this.dockingId = new UIID(`${this.id}.Docking`);
        this.rootWindow = new UIWindow({
            title: options.title,
            id: new UIID(`${this.id}.Root`),
            windowClass: new UIWindowClass({
                classId: new UIID('GlobalDocking'),
                dockingAllowUnclassed: false
            }),
            dockSpace: true,
            dockSpaceId: new UIID(`${this.id}.DockingContainer`),
            dockSpaceFlags: UIDockNodeFlags.PassthruCentralNode,
            dockSpaceWindowClass: new UIWindowClass({
                classId: this.dockingId,
                dockingAllowUnclassed: false
            })
        });

        // Keep the root window in this Subeditor's window list.
        this.windows.push(this.rootWindow);
    }

    addModal(modal: EditorModal): void {
        this.rootWindow.children.push(modal);
    }

    onSwapChainInvalidated() {

    }

    onDestroy() {
        for (const tool of this.tools) {
            tool.onDestroy();
        }
    }

    onRender() {
        let visible = false;
        for (const window of this.windows) {
            window.render();
            visible ||= (!window.collapsed) && window.open;
        }

        if (visible) {
            for (const tool of this.tools) {
                tool.onRender();
            }
        }


        this.rootWindow.children = this.rootWindow.children.filter(child => {
            if (child instanceof EditorModal) {
                return child.popup.open;
            }

            return true;
        });
    }

    onUpdate(deltaTime: number): void {

    }

    bringToFront() {
        this.rootWindow.bringToFront();
    }

    updateWindowState(title: string) {
        this.id = getSubeditorIdString(this);
        this.dockingId = new UIID(`${this.id}.Docking`);
        this.rootWindow.title = title;
        this.rootWindow.id = new UIID(`${this.id}.Root`);
        this.rootWindow.windowClass = new UIWindowClass({
            classId: new UIID('GlobalDocking'),
            dockingAllowUnclassed: false
        });
        this.rootWindow.dockSpaceId = new UIID(`${this.id}.DockingContainer`);
        this.rootWindow.dockSpaceWindowClass = new UIWindowClass({
            classId: this.dockingId,
            dockingAllowUnclassed: false
        });
    }
}