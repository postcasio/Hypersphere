import { Component } from "./Component";

/**
 * Point light component.
 *
 * Mapped to SceneBuffer pointLights as follows:
 * - PositionRange = vec4(entity.Transform.position, range)
 * - ColorIntensity = vec4(color, intensity)
 * - CastsShadows = castsShadows ? 1 : 0
 */
export class PointLightComponent extends Component {
    // RGB color of the light (default: white)
    color: Vec3 = new Vec3(1);

    // Brightness multiplier
    intensity: number = 1.0;

    // Effective radius used for attenuation
    range: number = 10.0;

    // Whether this light should cast shadows
    castsShadows: boolean = false;

    dispose(): void { }
}

