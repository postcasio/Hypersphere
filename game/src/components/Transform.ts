import {Component} from "./Component";
import {
    buildPropertyListFromObject,
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    instanceOf
} from "../editor/editor-properties";

const mat4tmp = new Mat4(1.0);
const mat3tmp = new Mat3(1.0);
const quattmp = new Quat(0, 0, 0, 1);

export class TransformComponent extends Component {
    position: Vec3 = new Vec3(0);
    rotation: Quat = new Quat(0, 0, 0, 1);
    scale: Vec3 = new Vec3(1);
    euler: Vec3 = new Vec3(0);

    transform: Mat4 = new Mat4(1.0);

    dispose(): void {}

    getTransform(): Mat4 {
        return this.transform.setFromTranslationRotationScale(this.position, this.rotation, this.scale);
    }

    lookAt(target: Vec3, up: Vec3 = Vec3.UP) {
        mat4tmp.lookAt(this.position, target, up);
        mat4tmp.transpose();

        mat3tmp.set(mat4tmp);

        this.rotation.set(mat3tmp);

        this.euler.eulerAngles(this.rotation);
    }

    rotateOnAxis(axis: Vec3, angle: number) {
        quattmp.set(this.rotation);
        this.rotation.angleAxis(angle, axis);
        this.rotation.multiply(quattmp);
    }

    rotateX(angle: number) {
        this.rotateOnAxis(Vec3.X_AXIS, angle);
    }

    rotateY(angle: number) {
        this.rotateOnAxis(Vec3.Y_AXIS, angle);
    }

    rotateZ(angle: number) {
        this.rotateOnAxis(Vec3.Z_AXIS, angle);
    }

    static [EDITOR_PROPERTIES_FOR('TransformComponent')](obj: TransformComponent): EditorProperties<TransformComponent> {
        return {
            name: 'Transform',
            properties: [
                {name: 'Position', key: 'position', type: instanceOf(Vec3)},
                {name: 'Rotation', key: 'rotation', type: instanceOf(Quat)},
                {name: 'Scale', key: 'scale', type: instanceOf(Vec3)},
            ],
            createUI(obj: TransformComponent, heading: string) {
                const list = buildPropertyListFromObject({
                    object: obj,
                    id: 'TransformComponent',
                    heading: heading,
                    skipCreateUI: true
                });

                const eulerAnglesItem = buildPropertyListFromObject({
                    object: obj.euler,
                    id: 'TransformComponent.EulerAngles',
                    heading: 'Euler Angles',
                    onChange: (newValue: Vec3) => {
                        obj.euler.set(newValue);
                        obj.rotation.setFromEulerAngles(obj.euler);
                        console.log(`Updated rotation to ${obj.rotation.x}, ${obj.rotation.y}, ${obj.rotation.z}, ${obj.rotation.w} from Euler angles ${obj.euler.x}, ${obj.euler.y}, ${obj.euler.z}`);
                    }
                });

                list.children.push(eulerAnglesItem);

                return list;
            }
        }
    }
}