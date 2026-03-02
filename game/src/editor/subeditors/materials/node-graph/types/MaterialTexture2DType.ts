import {MaterialValueType} from "./MaterialValueType";
import {Value} from "../../../../node-graph/Value";
import {AssetID, TextureType} from "../../../../../assets";
import {UITextureField} from "../../../../ui/UITextureField";
import type {ConstructorType} from "../../../../../types";
import {Color} from "../../../../../Color";
import {i32 as i32Schema} from "../../../../../StructDesc";
import {MaterialGraph} from "../MaterialGraph";

@MaterialGraph.typeRegistry.register({
    name: 'Texture2D',
    id: new AssetID('988509bb-3e52-4d9b-a143-e7a97063e5f4')
})
export class MaterialTexture2DType extends MaterialValueType<AssetID, ConstructorType<UITextureField>> {
    constructor() {
        super({
            name: 'texture2D',
            glslName: 'uint',
            fieldClass: UITextureField,
            withOptions: {
                textureType: TextureType.Texture2D
            },
            pinColor: Color.YELLOW,
            isScalar: true,
        });
    }

    getDefaultValue(): AssetID {
        return AssetID.Null;
    }

    getter(value: Value<MaterialTexture2DType>): AssetID | (() => AssetID) {
        return value.data;
    }

    getGlslValue(value: Value<MaterialTexture2DType>): string {
        return value.data.toString();
    }

    getSchema(value: Value<MaterialTexture2DType>) {
        return i32Schema();
    }

    serializeValue(value: Value<MaterialTexture2DType>): any {
        return value.data.toString();
    }

    deserializeValue(data: unknown): Value<MaterialTexture2DType> {
        return new Value({type: this as MaterialTexture2DType, data: new AssetID(String(data))});
    }

    clone() {
        return new MaterialTexture2DType();
    }
}

export function texture2D() {
    return new MaterialTexture2DType();
}

