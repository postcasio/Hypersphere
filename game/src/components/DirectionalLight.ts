import {Component} from "./Component";
import {bool, EDITOR_PROPERTIES_FOR, type EditorProperties, float, instanceOf} from "../editor/editor-properties";

/**
 * Directional light component.
 *
 * Mapped to SceneBuffer directionalLights as follows:
 * - Direction = vec4(direction, 0)
 * - ColorIntensity = vec4(color, intensity)
 * - CastsShadows = castsShadows ? 1 : 0
 */
export class DirectionalLightComponent extends Component {
    // Unit-ish direction vector indicating light direction (world space)
    // Convention: points FROM light towards the scene (shader uses -direction)
    direction: Vec3 = new Vec3(0, -1, 0);

    // RGB color of the light (default: white)
    color: Vec3 = new Vec3(1);

    // Brightness multiplier
    intensity: number = 1.0;

    // Whether this light should cast shadows
    castsShadows: boolean = false;

    dispose(): void {}

    static [EDITOR_PROPERTIES_FOR('DirectionalLightComponent')](obj: DirectionalLightComponent): EditorProperties<DirectionalLightComponent> {
        return {
            name: 'Directional Light',
            properties: [
                {name: 'Position', key: 'direction', type: instanceOf(Vec3)},
                {name: 'Color', key: 'color', type: instanceOf(Vec3)},
                {name: 'Intensity', key: 'intensity', type: float()},
                {name: 'Casts Shadows', key: 'castsShadows', type: bool()}
            ]
        }
    }
}

