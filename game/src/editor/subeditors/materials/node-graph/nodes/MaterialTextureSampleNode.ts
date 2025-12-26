import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {MaterialValueType} from "../types/MaterialValueType";
import {texture2D, textureCube, vec2, vec3, vec4} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";

interface MaterialTextureSampleNodeOptions<T extends MaterialValueType> extends NodeOptions<MaterialAttribute<T>> {
    textureType?: T;
}

const variants = [
    {name: 'Texture Sample 2D', withOptions: {textureType: texture2D()}},
    {name: 'Texture Sample Cube', withOptions: {textureType: textureCube()}}
];

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('f7409db7-9f66-4203-9451-eee115573fb4'),
    name: 'Texture Sample',
    description: 'Sample a 2D or cube texture using bindless sampling.',
    category: 'Textures',
    variants
})
export class MaterialTextureSampleNode<T extends MaterialValueType> extends MaterialNode {
    constructor(options: MaterialTextureSampleNodeOptions<T>) {
        super({
            ...options,
            includes: ['GlobalBindlessTextures']
        });

        const textureType = options.textureType ?? texture2D();

        // Texture input - accepts either texture2D or textureCube
        const textureAttr = new MaterialAttribute({
            node: this,
            title: 'Texture',
            ioType: AttributeIO.Input,
            type: textureType,
            validTypes: variants.map(v => v.withOptions.textureType),
            value: new Value({type: textureType, data: textureType.getDefaultValue()}),
            isParameterizable: true,
            isModifiable: true,
            onTypeChange: (newType: MaterialValueType) => {
                // update widget title to reflect variant
                this.name = this.widget.title = `${variants.find(variant => variant.withOptions.textureType === newType)?.name ?? 'Texture Sample'}`;

                // change coords attribute type depending on texture type
                const coordsAttr = this.attributes[1] as MaterialAttribute;
                if (!coordsAttr) return;

                if (newType.name === 'textureCube') {
                    coordsAttr.changeType(vec3());
                } else {
                    coordsAttr.changeType(vec2());
                }
            }
        });

        this.addAttribute(textureAttr);

        // Coords input - vec2 for 2D textures, vec3 for cube textures
        const coordsType = textureType.name === 'textureCube' ? vec3() : vec2();
        const coordsAttr = new MaterialAttribute({
            node: this,
            title: 'Coords',
            ioType: AttributeIO.Input,
            type: coordsType,
            // Only allow the current coords type as a valid type. We'll update this array
            // when the texture type changes so the coords attribute's validTypes always
            // contains exactly one entry (the current type).
            validTypes: [coordsType],
            value: new Value({type: coordsType, data: coordsType.getDefaultValue()}),
            isParameterizable: true,
            isModifiable: true
        });

        this.addAttribute(coordsAttr);

        // Outputs - RGBA (vec4) and RGB (vec3, derived from RGBA.rgb)
        this.addAttribute(new MaterialAttribute({
            node: this,
            title: 'RGBA',
            ioType: AttributeIO.Output,
            type: vec4(),
            value: new Value({type: vec4(), data: vec4().getDefaultValue()}),
            isParameterizable: false,
            isModifiable: false
        }));

        this.addAttribute(new MaterialAttribute({
            node: this,
            title: 'RGB',
            ioType: AttributeIO.Output,
            type: vec3(),
            value: new Value({type: vec3(), data: vec3().getDefaultValue()}),
            isParameterizable: false,
            isModifiable: false
        }));

        this.attachAttributeEvents();
    }

    getCode(compiler: Compiler) {
        const textureAttr = this.attributes[0]!;
        const coordsAttr = this.attributes[1]!;
        const rgbaAttr = this.attributes[2]!; // vec4 output
        const rgbAttr = this.attributes[3]!;  // vec3 output

        // If neither output is used, generate nothing
        if (!rgbaAttr.isConnected() && !rgbAttr.isConnected()) return [];

        const textureTypeName = textureAttr.type.name;
        const textureValue = compiler.getAttributeValue(textureAttr);
        const coordsValue = compiler.getAttributeValue(coordsAttr);

        const fn = textureTypeName === 'textureCube' ? 'bindlessTextureCube' : 'bindlessTexture';

        // Sample once into a temporary vec4
        // Use Compiler.mangleName to generate a unique temporary identifier
        const tempSampleId = compiler.mangleTempName('sample');
        const sampleLine = `${vec4().getGlslName()} ${tempSampleId} = ${fn}(${textureValue}, ${coordsValue});`;

        const lines: string[] = [sampleLine];

        if (rgbaAttr.isConnected()) {
            const outId = compiler.getAttributeIdentifier(rgbaAttr);
            lines.push(`${rgbaAttr.type.getGlslName()} ${outId} = ${tempSampleId};`);
        }

        if (rgbAttr.isConnected()) {
            const outId = compiler.getAttributeIdentifier(rgbAttr);
            lines.push(`${rgbAttr.type.getGlslName()} ${outId} = ${tempSampleId}.rgb;`);
        }

        return lines;
    }
}
