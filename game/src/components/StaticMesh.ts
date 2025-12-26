import {Component} from "./Component";
import {StaticMesh} from "../assets/StaticMesh";
import {EDITOR_PROPERTIES_FOR, type EditorProperties, instanceOf} from "../editor/editor-properties";

export class StaticMeshComponent extends Component {
    staticMesh?: StaticMesh;

    dispose(): void {
        this.staticMesh?.dispose();
    }

    static [EDITOR_PROPERTIES_FOR('StaticMeshComponent')](obj: StaticMeshComponent): EditorProperties<StaticMeshComponent> {
        return {
            name: 'StaticMesh',
            properties: [
                {key: 'staticMesh', name: obj.staticMesh?.name ?? 'StaticMesh', type: instanceOf(StaticMesh, {swappableAsset: true})}
            ]
        };
    }
}