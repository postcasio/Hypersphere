import {Component} from "./Component";
import { Camera } from "../world/Camera";
import {
    bool,
    EDITOR_PROPERTIES_FOR, type EditorProperties,
    instanceOf
} from "../editor/editor-properties";

export class CameraComponent extends Component {
    camera: Camera = new Camera();

    inheritScreenAspectRatio: boolean = false;

    dispose(): void {}

    static [EDITOR_PROPERTIES_FOR('CameraComponent')](obj: CameraComponent): EditorProperties<CameraComponent> {
        return {
            name: 'Camera',
            properties: [
                {
                    key: "camera",
                    name: "Camera Properties",
                    type: instanceOf(Camera)
                },
                {
                    key: 'inheritScreenAspectRatio',
                    name: 'Inherit Screen Aspect Ratio',
                    type: bool()
                }
            ]
        };
    }
}