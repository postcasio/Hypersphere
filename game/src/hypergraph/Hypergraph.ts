import {Registry, type RegistryRegistrationOptions} from "../Registry";
import type {ConstructorType} from "../types";
import type {ValueType} from "../editor/node-graph/ValueType";
import type {Library} from "../library/Library";
import {Class, type ClassTemplateArgument} from "../assets";
import type {HypergraphType} from "./types/HypergraphType";

type ClassFactory<T extends object = object> = (library: Library) => Promise<Class<T>>;

/** Provides runtime services for the Hypergraph system. */
export class Hypergraph {
    static typeRegistry: Registry<ConstructorType<ValueType>> = new Registry();
    static classRegistry: Registry<ClassFactory> = new Registry();

    static registerClass(registration: RegistryRegistrationOptions<Class>) {
        return (item: ClassFactory) => {
            console.log(`Registering native Class asset: ${registration.name}: ${registration.id.toString()}`);
            Hypergraph.classRegistry.addRegistration(item, registration);
        };
    }

    static getTypesExtendingType(baseType?: HypergraphType): HypergraphType[] {
        const regs = Hypergraph.typeRegistry.getRegistrations();
        const res: HypergraphType[] = [];

        if (!baseType || baseType.isAny) {
            return regs.map(r => new (r.item)() as HypergraphType);
        }

        for (const reg of regs) {
            const Ctor = reg.item;

            const instance = new Ctor() as HypergraphType;

            if (instance && baseType.canAccept(instance)) {
                res.push(baseType.getExtendedType(instance) as HypergraphType);
            }
        }

        return res;
    }

    static getTypesMatchingTemplateArg(templateArg: ClassTemplateArgument): HypergraphType[] {
        return Hypergraph.getTypesExtendingType(templateArg.extendsType);
    }
}