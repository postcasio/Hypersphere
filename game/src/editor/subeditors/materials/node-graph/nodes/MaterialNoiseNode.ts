import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {MaterialValueType} from "../types/MaterialValueType";
import {enumOf, float, vec2, vec3} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";

enum NoiseFunction {
    Value1D = 0,
    Value2D = 1,
    Value3D = 2,

    Perlin2D = 3,
    Perlin3D = 4,
}

MaterialGraph.enumRegistry.register({
    id: new AssetID('1a159914-a252-4f78-a9ae-d9022c0e6686'),
    name: 'NoiseFunction'
})(NoiseFunction);

type NoisePinDef = {
    key: string;
    title: string;
    ioType: AttributeIO;
    type: MaterialValueType;
    validTypes?: MaterialValueType[];
    parameterizable?: boolean;
};

type NoiseFunctionDef = {
    name: string;
    inputs: NoisePinDef[];
    outputs: NoisePinDef[];
    emit: (ctx: {
        compiler: Compiler;
        attrs: MaterialAttribute[];
    }) => string[];
};

const NOISE_DEFS: Record<NoiseFunction, NoiseFunctionDef> = {
    [NoiseFunction.Value1D]: {
        name: 'Value Noise 1D',
        inputs: [
            {key: 'x', title: 'X', ioType: AttributeIO.Input, type: float(), validTypes: [float()], parameterizable: true},
        ],
        outputs: [
            {key: 'out', title: 'Out', ioType: AttributeIO.Output, type: float()},
        ],
        emit: ({compiler, attrs}) => {
            // attrs: [function(static), ...inputs, ...outputs]
            const xAttr = attrs[1]!;
            const outAttr = attrs[2]!;
            if (!outAttr.isConnected()) return [];
            const x = compiler.getAttributeValue(xAttr);
            const outId = compiler.getAttributeIdentifier(outAttr);
            return [`${float().getGlslName()} ${outId} = hs_valueNoise1D(${x});`];
        }
    },
    [NoiseFunction.Value2D]: {
        name: 'Value Noise 2D',
        inputs: [
            {key: 'p', title: 'P', ioType: AttributeIO.Input, type: vec2(), validTypes: [vec2()], parameterizable: true},
        ],
        outputs: [
            {key: 'out', title: 'Out', ioType: AttributeIO.Output, type: float()},
        ],
        emit: ({compiler, attrs}) => {
            const pAttr = attrs[1]!;
            const outAttr = attrs[2]!;
            if (!outAttr.isConnected()) return [];
            const p = compiler.getAttributeValue(pAttr);
            const outId = compiler.getAttributeIdentifier(outAttr);
            return [`${float().getGlslName()} ${outId} = hs_valueNoise2D(${p});`];
        }
    },
    [NoiseFunction.Value3D]: {
        name: 'Value Noise 3D',
        inputs: [
            {key: 'p', title: 'P', ioType: AttributeIO.Input, type: vec3(), validTypes: [vec3()], parameterizable: true},
        ],
        outputs: [
            {key: 'out', title: 'Out', ioType: AttributeIO.Output, type: float()},
        ],
        emit: ({compiler, attrs}) => {
            const pAttr = attrs[1]!;
            const outAttr = attrs[2]!;
            if (!outAttr.isConnected()) return [];
            const p = compiler.getAttributeValue(pAttr);
            const outId = compiler.getAttributeIdentifier(outAttr);
            return [`${float().getGlslName()} ${outId} = hs_valueNoise3D(${p});`];
        }
    },
    [NoiseFunction.Perlin2D]: {
        name: 'Perlin Noise 2D',
        inputs: [
            {key: 'p', title: 'P', ioType: AttributeIO.Input, type: vec2(), validTypes: [vec2()], parameterizable: true},
        ],
        outputs: [
            {key: 'out', title: 'Out', ioType: AttributeIO.Output, type: float()},
        ],
        emit: ({compiler, attrs}) => {
            const pAttr = attrs[1]!;
            const outAttr = attrs[2]!;
            if (!outAttr.isConnected()) return [];
            const p = compiler.getAttributeValue(pAttr);
            const outId = compiler.getAttributeIdentifier(outAttr);
            return [`${float().getGlslName()} ${outId} = hs_perlinNoise2D(${p});`];
        }
    },
    [NoiseFunction.Perlin3D]: {
        name: 'Perlin Noise 3D',
        inputs: [
            {key: 'p', title: 'P', ioType: AttributeIO.Input, type: vec3(), validTypes: [vec3()], parameterizable: true},
        ],
        outputs: [
            {key: 'out', title: 'Out', ioType: AttributeIO.Output, type: float()},
        ],
        emit: ({compiler, attrs}) => {
            const pAttr = attrs[1]!;
            const outAttr = attrs[2]!;
            if (!outAttr.isConnected()) return [];
            const p = compiler.getAttributeValue(pAttr);
            const outId = compiler.getAttributeIdentifier(outAttr);
            return [`${float().getGlslName()} ${outId} = hs_perlinNoise3D(${p});`];
        }
    },
};

const NOISE_VARIANTS = (Object.values(NoiseFunction)
    .filter(v => typeof v === 'number') as NoiseFunction[])
    .map(fn => ({name: NOISE_DEFS[fn].name, withOptions: {noiseFunction: fn}}));

const getNoiseDef = (fn: NoiseFunction): NoiseFunctionDef => NOISE_DEFS[fn] ?? NOISE_DEFS[NoiseFunction.Value2D];

interface MaterialNoiseNodeOptions extends NodeOptions<MaterialAttribute> {
    noiseFunction?: NoiseFunction;
}

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('26a70d6f-d26c-421c-949f-1f171b95a019'),
    name: 'Noise',
    description: 'Procedural noise functions (value noise, Perlin noise).',
    category: 'Math',
    variants: NOISE_VARIANTS,
})
export class MaterialNoiseNode extends MaterialNode {
    @Node.serializeAttributeRef
    noiseFunctionAttr: MaterialAttribute;

    constructor(options: MaterialNoiseNodeOptions) {
        super({
            ...options,
            includes: ['Noise'],
        });

        const fnDefault = options.noiseFunction ?? NoiseFunction.Value2D;

        const fnAttr = new MaterialAttribute({
            node: this,
            title: 'Function',
            ioType: AttributeIO.Static,
            type: enumOf(NoiseFunction),
            value: new Value({type: enumOf(NoiseFunction), data: fnDefault}),
            isParameterizable: false,
            isModifiable: true,
            fieldOnly: true,
        });

        this.addAttribute(fnAttr);
        this.noiseFunctionAttr = fnAttr;

        this.rebuildPins();
        this.attachAttributeEvents();
    }

    private rebuildPins() {
        // Remove everything except the static function selector.
        for (const attr of [...this.attributes]) {
            if (attr === this.noiseFunctionAttr) continue;
            this.removeAttribute(attr);
        }

        const fn = this.noiseFunctionAttr.value.data as NoiseFunction;
        const def = getNoiseDef(fn);

        const makeAttr = (pin: NoisePinDef) => new MaterialAttribute({
            node: this,
            title: pin.title,
            ioType: pin.ioType,
            type: pin.type,
            validTypes: pin.validTypes,
            value: new Value({type: pin.type, data: pin.type.getDefaultValue()}),
            isParameterizable: pin.ioType === AttributeIO.Input ? (pin.parameterizable ?? true) : false,
            isModifiable: pin.ioType !== AttributeIO.Output,
        });

        for (const pin of def.inputs) {
            this.addAttribute(makeAttr(pin));
        }

        for (const pin of def.outputs) {
            this.addAttribute(makeAttr(pin));
        }

        // Update title to match chosen function.
        this.name = this.widget.title = def.name;

        this.graph.removeInvalidEdges();
    }

    attachAttributeEvents() {
        this.noiseFunctionAttr.onChange = (_val: NoiseFunction) => {
            this.rebuildPins();
        };
    }

    getCode(compiler: Compiler): string[] {
        const fn = this.noiseFunctionAttr.value.data as NoiseFunction;
        const def = getNoiseDef(fn);
        return def.emit({compiler, attrs: this.attributes});
    }
}

