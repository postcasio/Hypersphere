import {
    EDITOR_PROPERTIES_FOR, type EditorProperties,
    enumOf,
    float,
    populatePropertyListFromEditorPropertyData
} from "../editor/editor-properties";

export enum ProjectionType {
    Perspective,
    Orthographic
}

export class Camera {
    projectionType: ProjectionType = ProjectionType.Perspective;
    projection: Mat4 = new Mat4(1.0);
    nearPlane: number = 0.1;
    farPlane: number = 1000.0
    fieldOfView: number = 60.0; // in degrees
    aspectRatio: number = 16 / 9;
    left: number = -1.0;
    right: number = 1.0;
    bottom: number = -1.0;
    top: number = 1.0;
    zoom: number = 1.0;

    setPerspectiveProjection(fov: number, aspectRatio: number, near: number, far: number) {
        this.projectionType = ProjectionType.Perspective;
        this.fieldOfView = fov;
        this.aspectRatio = aspectRatio;
        this.nearPlane = near;
        this.farPlane = far;

        this.updateProjection();
    }

    setOrthographicProjection(left: number, right: number, bottom: number, top: number, near: number, far: number) {
        this.projectionType = ProjectionType.Orthographic;
        this.nearPlane = near;
        this.farPlane = far;
        this.left = left;
        this.right = right;
        this.bottom = bottom;
        this.top = top;

        this.updateProjection();
    }

    updateProjection() {
        switch (this.projectionType) {
            case ProjectionType.Perspective:
                this.projection.setPerspectiveProjection(this.fieldOfView, this.aspectRatio, this.nearPlane, this.farPlane);
                break;
            case ProjectionType.Orthographic:
                this.projection.setOrthographicProjection(this.left, this.right, this.bottom, this.top, this.nearPlane, this.farPlane);
                break;
        }
    }

    static [EDITOR_PROPERTIES_FOR('Camera')](obj: Camera): EditorProperties<Camera>{
        return {
            name: 'Camera',
            properties: [
                {key: 'projectionType', type: enumOf(ProjectionType), name: 'Projection Type'},
                {key: 'nearPlane', type: float(), name: 'Near Plane'},
                {key: 'farPlane', type: float(), name: 'Far Plane'},
                {key: 'fieldOfView', type: float(), name: 'Field of View'},
                {key: 'aspectRatio', type: float(), name: 'Aspect Ratio'},
                {key: 'left', type: float(), name: 'Left'},
                {key: 'right', type: float(), name: 'Right'},
                {key: 'bottom', type: float(), name: 'Bottom'},
                {key: 'top', type: float(), name: 'Top'},
                {key: 'zoom', type: float(), name: 'Zoom'}
            ],

            createFieldWidget(obj: Camera, list: UIPropertyList): UIWidget {
                return new UIButton({
                    id: 'Camera.UpdateProjectionButton',
                    label: 'Update Projection',
                    onClick: () => {
                        obj.updateProjection();
                    }
                });
            },

            createUI(obj: Camera): UIPropertyList {
                const list = new UIPropertyList({
                    id: new UIID('Camera.PropertyList'),
                    heading: 'Camera',
                    expanded: true
                });

                populatePropertyListFromEditorPropertyData({
                    properties: this.properties!,
                    object: obj,
                    propertyList: list,
                    id: 'Camera'
                });
                return list;
            }
        };
    }
}