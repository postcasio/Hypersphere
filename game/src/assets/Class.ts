import {Asset} from "./Asset";
import {AssetID} from "./AssetID";
import {Library} from "../library/Library";
import {ClassLoader} from "./loaders/Class";
import {AssetRef} from "./AssetRef";
import type {ConstructorType} from "../types";
import {
    EDITOR_PROPERTIES_FOR,
    type EditorProperties,
    assetRefOf, classAssetRefOf
} from "../editor/editor-properties";
import type {HypergraphType} from "../hypergraph/types/HypergraphType";
import type {ValueData} from "../editor/node-graph/Value";
import {formatAvailableDefaultTemplateArguments, ClassType} from "../hypergraph/types";
import {objectAssetId} from "../hypergraph/nativeClassIds";


export interface ClassMethodArgument<T extends HypergraphType = HypergraphType> {
    name: string;
    type: T;
}

export interface ClassMethod<TRet extends HypergraphType = HypergraphType, TArg extends ClassMethodArgument[] = ClassMethodArgument[]> {
    name: string;
    returnType: TRet;
    arguments: TArg;
}

export interface ClassProperty<T extends HypergraphType = HypergraphType> {
    name: string;
    type: T;
    initialValue: ValueData<T>;
}

export interface ClassNativeRef<T> {
    nativeClass: ConstructorType<T>;
}

export interface ClassScriptRef {
    code: string;
}

export interface ClassTemplateArgument {
    name: string;
    extendsType: HypergraphType;
    defaultType?: HypergraphType;
}

export type ClassScript<T> = ClassNativeRef<T> | ClassScriptRef;

interface ClassOptions<T> {
    id: AssetID;
    name: string;
    script: ClassScript<T>;
    parent?: AssetRef<Class>;
    parentType?: HypergraphType;
    methods?: ClassMethod<HypergraphType, ClassMethodArgument[]>[];
    properties?: ClassProperty<HypergraphType>[];
    ctor?: ClassMethod<HypergraphType, ClassMethodArgument[]>;
    templateArgs?: ClassTemplateArgument[];
}

export function formatTemplateArg(arg: ClassTemplateArgument)  {
    let name = arg.name;

    if (arg.extendsType) {
        name += ` extends ${arg.extendsType.name}`;
    }

    return name;
}

@Library.assetClassRegistry.register({
    id: new AssetID('1df1cdc4-99ef-48ed-8b1a-68e1cc21f57d'),
    name: 'Class',
    description: 'An actor class definition used to create actors in a scene.',
    loader: new ClassLoader(),
})
export class Class<T extends object = object> extends Asset {
    classInfo: ClassScript<T>;
    parent?: AssetRef<Class>;
    parentType?: HypergraphType;
    templateArgs: ClassTemplateArgument[];
    ctor?: ClassMethod<HypergraphType, ClassMethodArgument[]>;
    methods: ClassMethod<HypergraphType, ClassMethodArgument[]>[];
    properties: ClassProperty<HypergraphType>[];

    constructor(options: ClassOptions<T>) {
        super(options.id, options.name);

        this.classInfo = options.script;
        this.parent = options.parent;
        this.parentType = options.parentType;
        this.methods = options.methods ?? [];
        this.properties = options.properties ?? [];
        this.templateArgs = options.templateArgs ?? [];
        this.ctor = options.ctor;
    }

    dispose() {}

    /**
     * Returns the explicit parentType if set, otherwise creates a ClassType based on the parent.
     */
    getEffectiveParentType(): HypergraphType | undefined {
        if (this.parentType) {
            return this.parentType;
        }

        if (this.parent) {
            return new ClassType({ classAsset: this.parent });
        }

        return undefined;
    }

    clone(): Class<T> {
        return new Class({
            id: AssetID.Null,
            name: this.name,
            script: {...this.classInfo},
            parent: this.parent,
            parentType: this.parentType,
            methods: this.methods.map(m => ({
                name: m.name,
                returnType: m.returnType,
                arguments: [...m.arguments]
            })),
            properties: this.properties.map(p => ({
                name: p.name,
                type: p.type,
                initialValue: p.initialValue
            }))
        });
    }

    static [EDITOR_PROPERTIES_FOR('Class')](obj: Class): EditorProperties<Class> {
        return {
            name: 'Class',
            properties: [
                { key: 'parent', name: 'Parent', type: classAssetRefOf(objectAssetId)}
            ]
        };
    }

    isInstanceOf(classAsset: Class): boolean {
        let currentClass: Class | undefined = this;

        while (currentClass) {
            if (currentClass.id.equals(classAsset.id)) {
                return true;
            }

            if (currentClass.parent && currentClass.parent.asset) {
                currentClass = currentClass.parent.asset;
            } else {
                currentClass = undefined;
            }
        }

        return false;
    }

    formatTypeName(templateValues?: HypergraphType[]): string {
        let typeName = this.name;

        if (this.templateArgs.length > 0) {
            const formatted = formatAvailableDefaultTemplateArguments(templateValues ?? [], this.templateArgs);

            typeName += `<${formatted}>`;
        }

        return typeName;
    }
}