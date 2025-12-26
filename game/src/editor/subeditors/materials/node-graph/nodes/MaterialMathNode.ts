import {MaterialNode} from "../MaterialNode";
import {MaterialAttribute} from "../MaterialAttribute";
import {Node, type NodeOptions} from "../../../../node-graph/Node";
import {AttributeIO} from "../../../../node-graph/Attribute";
import {Value} from "../../../../node-graph/Value";
import type {MaterialValueType} from "../types/MaterialValueType";
import {
    enumOf,
    float,
    int,
    ivec2,
    ivec3,
    ivec4,
    uvec2,
    uvec3,
    uvec4,
    vec2,
    vec3,
    vec4
} from "../types";
import type {Compiler} from "../compiler/Compiler";
import {AssetID} from "../../../../../assets/AssetID";
import {MaterialGraph} from "../MaterialGraph";

enum MathOperation {
    Add = 0,
    Subtract = 1,
    Multiply = 2,
    Divide = 3,
    Dot = 4,
    Cross = 5,
    Modulo = 6,

    // Unary operations
    Negate = 7,
    Abs = 8,
    Floor = 9,
    Ceil = 10,
    Round = 11,
    Trunc = 12,
    Fract = 13,
    Sqrt = 14,
    Sin = 15,
    Cos = 16,
    Tan = 17,
    Exp = 18,
    Log = 19,
    Normalize = 20,
    Length = 21,

    // Binary float ops
    Step = 22
}

MaterialGraph.enumRegistry.register({
    id: new AssetID('3f8e18c9-a3e0-4c44-98d4-61531dadf4c2'),
    name: 'MathOperation'
})(MathOperation);

const numericScalarTypes = [float(), int()];
const vectorTypes = [vec2(), vec3(), vec4(), ivec2(), ivec3(), ivec4(), uvec2(), uvec3(), uvec4()];
const supportedTypes = [...numericScalarTypes, ...vectorTypes];

const floatScalarTypes = [float()];
const floatVectorTypes = [vec2(), vec3(), vec4()];
const floatTypes = [...floatScalarTypes, ...floatVectorTypes];

type MathOperandIndex = 0 | 1;

type MathEmitContext = {
    compiler: Compiler;
    aAttr: MaterialAttribute;
    bAttr: MaterialAttribute;
    outAttr: MaterialAttribute;
};

type MathOperationDef = {
    name: string;
    operandCount: 1 | 2;
    operandTypes: Record<MathOperandIndex, MaterialValueType[]>;
    inferOutputType: (aType: MaterialValueType, bType?: MaterialValueType) => MaterialValueType;
    emitGlsl: (ctx: MathEmitContext) => string[];
    canReceiveInput?: (args: {
        operandIndex: MathOperandIndex;
        incomingType: MaterialValueType;
        otherType: MaterialValueType;
    }) => boolean;
};

const isIntLikeType = (t: MaterialValueType) => t.name.startsWith('i') || t.name.startsWith('u') || t.name === 'int';

const emitBinaryOp = (op: string) => (ctx: MathEmitContext) => {
    const aVal = ctx.compiler.getAttributeValue(ctx.aAttr);
    const bVal = ctx.compiler.getAttributeValue(ctx.bAttr);
    const outId = ctx.compiler.getAttributeIdentifier(ctx.outAttr);
    const outTypeName = ctx.outAttr.type.getGlslName();
    return [`${outTypeName} ${outId} = ${aVal} ${op} ${bVal};`];
};

const emitUnaryOp = (emitExpr: (aVal: string) => string) => (ctx: MathEmitContext) => {
    const aVal = ctx.compiler.getAttributeValue(ctx.aAttr);
    const outId = ctx.compiler.getAttributeIdentifier(ctx.outAttr);
    const outTypeName = ctx.outAttr.type.getGlslName();
    return [`${outTypeName} ${outId} = ${emitExpr(aVal)};`];
};

const emitUnaryFunc = (fn: string) => emitUnaryOp((aVal) => `${fn}(${aVal})`);
const emitBinaryFunc = (fn: string) => (ctx: MathEmitContext) => {
    const aVal = ctx.compiler.getAttributeValue(ctx.aAttr);
    const bVal = ctx.compiler.getAttributeValue(ctx.bAttr);
    const outId = ctx.compiler.getAttributeIdentifier(ctx.outAttr);
    const outTypeName = ctx.outAttr.type.getGlslName();
    return [`${outTypeName} ${outId} = ${fn}(${aVal}, ${bVal});`];
};

// Single source of truth for supported operations.
const MATH_OPERATION_DEFS: Record<MathOperation, MathOperationDef> = {
    [MathOperation.Add]: {
        name: 'Add',
        operandCount: 2,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType, bType) => {
            if (!bType) return aType;
            if (aType.canAccept(bType)) return aType;
            if (aType.isVector && bType.isScalar) return aType;
            if (bType.isVector && aType.isScalar) return bType;
            if (aType.isScalar && bType.isScalar) return (aType.name === 'float' || bType.name === 'float') ? float() : int();
            return aType;
        },
        emitGlsl: emitBinaryOp('+'),
        canReceiveInput: ({incomingType, otherType}) => {
            // allow scalar-scalar, scalar-vector, vector-scalar, vector-vector only if exact vector match
            if (incomingType.isVector && otherType.isVector) return incomingType.canAccept(otherType);
            if (incomingType.isVector && otherType.isScalar) return true;
            if (incomingType.isScalar && otherType.isVector) return true;
            if (incomingType.isScalar && otherType.isScalar) return true;
            return incomingType.canAccept(otherType);
        }
    },
    [MathOperation.Subtract]: {
        name: 'Subtract',
        operandCount: 2,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType, bType) => {
            if (!bType) return aType;
            if (aType.canAccept(bType)) return aType;
            if (aType.isVector && bType.isScalar) return aType;
            if (bType.isVector && aType.isScalar) return bType;
            if (aType.isScalar && bType.isScalar) return (aType.name === 'float' || bType.name === 'float') ? float() : int();
            return aType;
        },
        emitGlsl: emitBinaryOp('-'),
        canReceiveInput: ({incomingType, otherType}) => {
            if (incomingType.isVector && otherType.isVector) return incomingType.canAccept(otherType);
            if (incomingType.isVector && otherType.isScalar) return true;
            if (incomingType.isScalar && otherType.isVector) return true;
            if (incomingType.isScalar && otherType.isScalar) return true;
            return incomingType.canAccept(otherType);
        }
    },
    [MathOperation.Multiply]: {
        name: 'Multiply',
        operandCount: 2,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType, bType) => {
            if (!bType) return aType;
            if (aType.canAccept(bType)) return aType;
            if (aType.isVector && bType.isScalar) return aType;
            if (bType.isVector && aType.isScalar) return bType;
            if (aType.isScalar && bType.isScalar) return (aType.name === 'float' || bType.name === 'float') ? float() : int();
            return aType;
        },
        emitGlsl: emitBinaryOp('*'),
        canReceiveInput: ({incomingType, otherType}) => {
            if (incomingType.isVector && otherType.isVector) return incomingType.canAccept(otherType);
            if (incomingType.isVector && otherType.isScalar) return true;
            if (incomingType.isScalar && otherType.isVector) return true;
            if (incomingType.isScalar && otherType.isScalar) return true;
            return incomingType.canAccept(otherType);
        }
    },
    [MathOperation.Divide]: {
        name: 'Divide',
        operandCount: 2,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType, bType) => {
            if (!bType) return aType;
            if (aType.canAccept(bType)) return aType;
            if (aType.isVector && bType.isScalar) return aType;
            if (bType.isVector && aType.isScalar) return bType;
            if (aType.isScalar && bType.isScalar) return (aType.name === 'float' || bType.name === 'float') ? float() : int();
            return aType;
        },
        emitGlsl: emitBinaryOp('/'),
        canReceiveInput: ({incomingType, otherType}) => {
            if (incomingType.isVector && otherType.isVector) return incomingType.canAccept(otherType);
            if (incomingType.isVector && otherType.isScalar) return true;
            if (incomingType.isScalar && otherType.isVector) return true;
            if (incomingType.isScalar && otherType.isScalar) return true;
            return incomingType.canAccept(otherType);
        }
    },
    [MathOperation.Modulo]: {
        name: 'Modulo',
        operandCount: 2,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType, bType) => {
            if (!bType) return aType;
            if (aType.canAccept(bType)) return aType;
            if (aType.isVector && bType.isScalar) return aType;
            if (bType.isVector && aType.isScalar) return bType;
            if (aType.isScalar && bType.isScalar) return (aType.name === 'float' || bType.name === 'float') ? float() : int();
            return aType;
        },
        emitGlsl: (ctx) => {
            const aVal = ctx.compiler.getAttributeValue(ctx.aAttr);
            const bVal = ctx.compiler.getAttributeValue(ctx.bAttr);
            const outId = ctx.compiler.getAttributeIdentifier(ctx.outAttr);
            const outTypeName = ctx.outAttr.type.getGlslName();

            // For floating types and float vectors, use GLSL mod(); for integer types use %
            if (isIntLikeType(ctx.outAttr.type)) {
                return [`${outTypeName} ${outId} = ${aVal} % ${bVal};`];
            }

            return [`${outTypeName} ${outId} = mod(${aVal}, ${bVal});`];
        },
        canReceiveInput: ({incomingType, otherType}) => {
            if (incomingType.isVector && otherType.isVector) return incomingType.canAccept(otherType);
            if (incomingType.isVector && otherType.isScalar) return true;
            if (incomingType.isScalar && otherType.isVector) return true;
            if (incomingType.isScalar && otherType.isScalar) return true;
            return incomingType.canAccept(otherType);
        }
    },
    [MathOperation.Dot]: {
        name: 'Dot',
        operandCount: 2,
        operandTypes: {0: vectorTypes, 1: vectorTypes},
        inferOutputType: (aType, bType) => {
            if (!bType) return float();
            if (aType.canAccept(bType) && aType.isVector) {
                return (aType.name.startsWith('i') || aType.name.startsWith('u')) ? int() : float();
            }
            return float();
        },
        emitGlsl: (ctx) => {
            const aVal = ctx.compiler.getAttributeValue(ctx.aAttr);
            const bVal = ctx.compiler.getAttributeValue(ctx.bAttr);
            const outId = ctx.compiler.getAttributeIdentifier(ctx.outAttr);
            const outTypeName = ctx.outAttr.type.getGlslName();
            return [`${outTypeName} ${outId} = dot(${aVal}, ${bVal});`];
        },
        canReceiveInput: ({incomingType, otherType}) => {
            // Both operands must be the same vector type (vecN / ivecN / uvecN)
            return incomingType.isVector && incomingType.canAccept(otherType);
        }
    },
    [MathOperation.Cross]: {
        name: 'Cross',
        operandCount: 2,
        operandTypes: {0: [vec3(), ivec3(), uvec3()], 1: [vec3(), ivec3(), uvec3()]},
        inferOutputType: (aType, bType) => {
            if (!bType) return vec3();
            if (aType.canAccept(bType) && (aType.name === 'vec3' || aType.name === 'ivec3' || aType.name === 'uvec3')) {
                return aType;
            }
            return vec3();
        },
        emitGlsl: (ctx) => {
            const aVal = ctx.compiler.getAttributeValue(ctx.aAttr);
            const bVal = ctx.compiler.getAttributeValue(ctx.bAttr);
            const outId = ctx.compiler.getAttributeIdentifier(ctx.outAttr);
            const outTypeName = ctx.outAttr.type.getGlslName();
            return [`${outTypeName} ${outId} = cross(${aVal}, ${bVal});`];
        },
        canReceiveInput: ({incomingType, otherType}) => {
            // Both operands must be 3-component vectors of the same type
            return incomingType.isVector && incomingType.vectorComponents.length === 3 && incomingType.canAccept(otherType);
        }
    },

    [MathOperation.Negate]: {
        name: 'Negate',
        operandCount: 1,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryOp((aVal) => `-${aVal}`)
    },
    [MathOperation.Abs]: {
        name: 'Abs',
        operandCount: 1,
        operandTypes: {0: supportedTypes, 1: supportedTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('abs')
    },

    // Float-only unary ops (GLSL defines these for float/vec only)
    [MathOperation.Floor]: {
        name: 'Floor',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('floor')
    },
    [MathOperation.Ceil]: {
        name: 'Ceil',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('ceil')
    },
    [MathOperation.Round]: {
        name: 'Round',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('round')
    },
    [MathOperation.Trunc]: {
        name: 'Trunc',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('trunc')
    },
    [MathOperation.Fract]: {
        name: 'Fract',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('fract')
    },
    [MathOperation.Sqrt]: {
        name: 'Sqrt',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('sqrt')
    },
    [MathOperation.Sin]: {
        name: 'Sin',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('sin')
    },
    [MathOperation.Cos]: {
        name: 'Cos',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('cos')
    },
    [MathOperation.Tan]: {
        name: 'Tan',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('tan')
    },
    [MathOperation.Exp]: {
        name: 'Exp',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('exp')
    },
    [MathOperation.Log]: {
        name: 'Log',
        operandCount: 1,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('log')
    },
    [MathOperation.Normalize]: {
        name: 'Normalize',
        operandCount: 1,
        operandTypes: {0: floatVectorTypes, 1: floatVectorTypes},
        inferOutputType: (aType) => aType,
        emitGlsl: emitUnaryFunc('normalize')
    },
    [MathOperation.Length]: {
        name: 'Length',
        operandCount: 1,
        operandTypes: {0: floatVectorTypes, 1: floatVectorTypes},
        inferOutputType: () => float(),
        emitGlsl: emitUnaryFunc('length')
    },

    [MathOperation.Step]: {
        name: 'Step',
        operandCount: 2,
        operandTypes: {0: floatTypes, 1: floatTypes},
        inferOutputType: (aType, bType) => {
            // GLSL: step(edge, x) returns same type as x (second operand)
            if (!bType) return aType;
            if (bType.isVector) return bType;
            return float();
        },
        emitGlsl: emitBinaryFunc('step'),
        canReceiveInput: ({incomingType, otherType}) => {
            // Allow scalar-scalar, scalar-vector, vector-scalar, vector-vector only if exact match.
            if (incomingType.isVector && otherType.isVector) return incomingType.canAccept(otherType);
            if (incomingType.isVector && otherType.isScalar) return true;
            if (incomingType.isScalar && otherType.isVector) return true;
            return true;
        }
    }
};

const MATH_OPERATION_VARIANTS = (Object.values(MathOperation)
    .filter(v => typeof v === 'number') as MathOperation[])
    .map(op => ({name: MATH_OPERATION_DEFS[op].name, withOptions: {operation: op}}));

const getOperationDef = (op: MathOperation): MathOperationDef => MATH_OPERATION_DEFS[op] ?? MATH_OPERATION_DEFS[MathOperation.Add];

interface MaterialMathNodeOptions<T extends MaterialValueType> extends NodeOptions<MaterialAttribute<T>> {
    operation?: MathOperation;
}

@MaterialGraph.nodeRegistry.register({
    id: new AssetID('50deceab-bde5-42e8-ac13-601ba5932140'),
    name: 'Math',
    description: 'Perform a math operation on two inputs.',
    category: 'Math',
    variants: MATH_OPERATION_VARIANTS
})
export class MaterialMathNode<T extends MaterialValueType> extends MaterialNode {
    // keep references to attribute objects so we don't rely on indices
    @Node.serializeAttributeRef
    operationAttr: MaterialAttribute;
    @Node.serializeAttributeRef
    aAttr: MaterialAttribute;
    @Node.serializeAttributeRef
    bAttr?: MaterialAttribute;
    @Node.serializeAttributeRef
    outAttr: MaterialAttribute;

    constructor(options: MaterialMathNodeOptions<T>) {
        super(options);


        // New: Operation attribute (moved to be the first/static attribute)
        const opDefault = options.operation ?? MathOperation.Add;
        const opAttr = new MaterialAttribute({
            node: this,
            title: 'Operation',
            ioType: AttributeIO.Static,
            type: enumOf(MathOperation),
            value: new Value({type: enumOf(MathOperation), data: opDefault}),
            isParameterizable: false,
            isModifiable: true,
            fieldOnly: true
        });

        // Add operation first so it appears at the top
        this.addAttribute(opAttr);

        this.operationAttr = opAttr;

        // Input A
        const aAttr = new MaterialAttribute({
            node: this,
            title: 'A',
            ioType: AttributeIO.Input,
            type: float(),
            validTypes: supportedTypes,
            value: new Value({type: float(), data: float().getDefaultValue()}),
            isParameterizable: true,
            isModifiable: true
        });

        // Input B (may be removed for unary operations)
        const bAttr = new MaterialAttribute({
            node: this,
            title: 'B',
            ioType: AttributeIO.Input,
            type: float(),
            validTypes: supportedTypes,
            value: new Value({type: float(), data: float().getDefaultValue()}),
            isParameterizable: true,
            isModifiable: true
        });

        // Output - will be set correctly by updateOutputType
        const outAttr = new MaterialAttribute({
            node: this,
            title: 'Out',
            ioType: AttributeIO.Output,
            type: float(),
            value: new Value({type: float(), data: float().getDefaultValue()}),
            isParameterizable: false,
            isModifiable: false
        });

        // Add inputs/outputs after operation so Operation remains at top
        this.addAttribute(aAttr);
        this.addAttribute(bAttr);
        this.addAttribute(outAttr);

        // store named refs for later methods to use
        this.aAttr = aAttr;
        this.bAttr = bAttr;
        this.outAttr = outAttr;

        // Ensure attribute validTypes reflect the current operation
        this.updateOperandInputs();
        this.updateValidTypes();
        this.updateOutputType();
        this.attachAttributeEvents();
    }

    // Ensure the node's input pins match the selected operation (1 or 2 operands).
    private updateOperandInputs() {
        const op = this.operationAttr.value.data as MathOperation;
        const def = getOperationDef(op);

        if (def.operandCount === 1) {
            if (this.bAttr) {
                this.removeAttribute(this.bAttr);
                this.bAttr = undefined;
            }

            // Clean up any edges that referenced the removed attribute and refresh UI links.
            this.graph.removeInvalidEdges();
            return;
        }

        // operandCount === 2
        if (!this.bAttr) {
            const newB = new MaterialAttribute({
                node: this,
                title: 'B',
                ioType: AttributeIO.Input,
                type: float(),
                validTypes: supportedTypes,
                value: new Value({type: float(), data: float().getDefaultValue()}),
                isParameterizable: true,
                isModifiable: true
            });

            // Insert B right before Out when possible; otherwise append.
            const outIndex = this.attributes.indexOf(this.outAttr);

            this.attributes.splice(outIndex, 0, newB as any);
            this.widget.children.splice(this.widget.children.indexOf(this.outAttr.widget), 0, newB.createWidget());

            this.bAttr = newB;

            // Rebuild links (and in case we had stale edges, prune them too).
            this.graph.removeInvalidEdges();
        }
    }

    // New: enforce type compatibility when attempting to connect attributes
    canReceiveInput(attribute: MaterialAttribute, fromAttribute: MaterialAttribute): boolean {
        // Only validate for input slots on this node; for outputs or other nodes, defer to default behavior
        if (attribute.ioType !== AttributeIO.Input) return true;

        const op = this.operationAttr.value.data as MathOperation;
        const def = getOperationDef(op);

        const attributeIndex: MathOperandIndex | undefined = attribute === this.aAttr ? 0 : (attribute === this.bAttr ? 1 : undefined);
        if (attributeIndex === undefined) return true;

        // Unary: only A exists
        if (def.operandCount === 1) {
            return attributeIndex === 0 && (def.operandTypes[0] ?? supportedTypes).some(t => t.canAccept(fromAttribute.type));
        }

        // Binary
        const incomingType = fromAttribute.type;
        const allowedIncomingTypes = def.operandTypes[attributeIndex] ?? supportedTypes;

        // Incoming must be allowed for this operand
        if (!allowedIncomingTypes.some(t => t.canAccept(incomingType))) return false;

        // Find other operand and validate it is allowed too
        const otherIndex: MathOperandIndex = attributeIndex === 0 ? 1 : 0;
        const otherAttr = otherIndex === 0 ? this.aAttr : this.bAttr;
        if (!otherAttr) return false;

        const otherType = otherAttr.type;

        const allowedOtherTypes = def.operandTypes[otherIndex] ?? supportedTypes;
        if (!allowedOtherTypes.some(t => t.canAccept(otherType))) return false;

        // Operation-specific rules (data-driven)
        return def.canReceiveInput ? def.canReceiveInput({operandIndex: attributeIndex, incomingType, otherType}) : true;
    }

    // Update the `validTypes` arrays on the input attributes according to the current operation.
    updateValidTypes() {
        const op = this.operationAttr.value.data as MathOperation;
        const def = getOperationDef(op);

        const applyValidTypes = (attr: MaterialAttribute, allowed: MaterialValueType[]) => {
            attr.validTypes = allowed;

            const current = attr.type;
            const stillAllowed = allowed.some(t => t.canAccept(current));
            if (!stillAllowed && allowed.length > 0) {
                const preferred = allowed.find(t => t.name === 'float') || allowed[0];
                if (preferred) attr.changeType(preferred);
            }

            this.updateAttributeWidget(attr);
        };

        applyValidTypes(this.aAttr, def.operandTypes[0] ?? supportedTypes);

        if (def.operandCount === 2 && this.bAttr) {
            applyValidTypes(this.bAttr, def.operandTypes[1] ?? supportedTypes);
        }
    }

    updateOutputType() {
        const aAttr = this.aAttr;
        const outAttr = this.outAttr;

        const aType = aAttr.type;
        const bType = this.bAttr?.type;

        const op = this.operationAttr.value.data as MathOperation;
        const def = getOperationDef(op);

        const newOutType = def.inferOutputType(aType, bType);

        if (!outAttr.type.canAccept(newOutType)) {
            outAttr.changeType(newOutType);
        }

        // Use authoritative name
        this.name = this.widget.title = def.name;
    }

    getCode(compiler: Compiler) {
        const aAttr = this.aAttr;
        const bAttr = this.bAttr;
        const outAttr = this.outAttr;

        if (!outAttr.isConnected()) return [];

        const op = this.operationAttr.value.data as MathOperation;
        const def = getOperationDef(op);

        if (def.operandCount === 2 && !bAttr) return [];
        if (def.operandCount === 1 && bAttr) {
            // Shouldn't happen, but be safe.
            return [];
        }

        return def.emitGlsl({
            compiler,
            aAttr,
            bAttr: bAttr as any,
            outAttr
        });
    }

    attachAttributeEvents() {
        this.operationAttr.onChange = (_val: MathOperation) => {
            this.updateOperandInputs();
            this.updateValidTypes();
            this.updateOutputType();
        }

        this.aAttr.onTypeChange = () => this.updateOutputType();
        if (this.bAttr) {
            this.bAttr.onTypeChange = () => this.updateOutputType();
        }
    }
}
