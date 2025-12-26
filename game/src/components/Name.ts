import {Component} from "./Component";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    string
} from "../editor/editor-properties";

export class NameComponent extends Component {
    name: string;

    dispose(): void {}

    constructor(name: string) {
        super();
        this.name = name;
    }

    static [EDITOR_PROPERTIES_FOR('NameComponent')](obj: NameComponent): EditorProperties<NameComponent> {
        return {
            name: 'Name',
            properties: [
                {key: 'name', name: 'Name', type: string()}
            ]
        };
    }
}