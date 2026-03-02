import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {AssetID, TextureType} from "../../../../../assets";
import {UITextureField} from "../../../../ui/UITextureField";
import type {ConstructorType} from "../../../../../types";
import {Color} from "../../../../../Color";
import {i32 as i32Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";

@MaterialGraph.typeRegistry.register({
    name: 'TextureCube',
    id: new AssetID('8753ee4b-6af8-4179-8576-29fb153d7594')
})
export class MaterialTextureCubeType extends MaterialValueType<AssetID, ConstructorType<UITextureField>> {
    constructor() {
        super({
            name: 'textureCube',
            glslName: 'uint',
            fieldClass: UITextureField,
            withOptions: {
                textureType: TextureType.TextureCube
            },
            pinColor: Color.YELLOW,
            isScalar: true,
        });
    }

    getDefaultValue(): AssetID {
        return AssetID.Null;
    }

    getter(value: Value<MaterialTextureCubeType>): AssetID | (() => AssetID) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialTextureCubeType>): string {
        return value.data.toString();
    }

    getSchema(value: Value<MaterialTextureCubeType>) {
        return i32Schema();
    }

    serializeValue(value: Value<MaterialTextureCubeType>): any {
        return value.data.toString();
    }

    deserializeValue(data: unknown): Value<MaterialTextureCubeType> {
        return new Value({type: this as MaterialTextureCubeType, data: new AssetID(String(data))});
    }

    clone() {
        return new MaterialTextureCubeType();
    }
}

export function textureCube() {
    return new MaterialTextureCubeType();
}

