import {SubeditorTool, type SubeditorToolOptions} from "../SubeditorTool";
import type {Subeditor} from "../Subeditor";
import type {Asset} from "../../../assets/Asset";
import {buildPropertyListFromObject} from "../../editor-properties";

export interface InspectorToolOptions<T extends Subeditor<Asset>> extends SubeditorToolOptions<T> {
    heading?: string;
}

export class InspectorTool<T extends Asset> extends SubeditorTool<Subeditor<T>> {
    container: UIScrollableContainer;
    target?: any;
    heading?: string;

    constructor(options: InspectorToolOptions<Subeditor<T>>) {
        super(options);

        this.heading = options.heading;
        this.container = new UIScrollableContainer({});
        this.window.children.push(this.container);
    }


    setTarget(object: any, heading: string) {
        this.heading = heading;
        this.target = object;
        this.container.children.length = 0;
        this.container.children.push(buildPropertyListFromObject({
            object: this.target,
            id: 'Inspector',
            heading: this.heading || 'Properties'
        }));
    }

    setCustom(list: UIPropertyList, heading: string) {
        this.heading = heading;
        this.target = undefined;
        this.container.children.length = 0;
        this.container.children.push(list);
    }

    clear() {
        this.heading = '';
        this.target = undefined;
        this.container.children.length = 0;
    }
}