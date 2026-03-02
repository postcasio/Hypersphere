import type {AssetID} from "./assets";
import type {ConstructorType, FirstArg} from "./types";

type WithOptionsIfConstructible<C> = C extends ConstructorType<any>
    ? (FirstArg<C> extends object ? { withOptions?: Partial<FirstArg<C>> } : {})
    : {};

export interface RegistryBaseInfo {
    id: AssetID;
    name?: string;
    category?: string;
    description?: string;
}

export type RegistryInfo<TItem, TExtraInfo = {}> = RegistryBaseInfo & TExtraInfo & WithOptionsIfConstructible<TItem>;

export type RegistryVariant<TItem, TExtraInfo = {}> = {
    name: string;
} & TExtraInfo & WithOptionsIfConstructible<TItem>;

export type RegistryRegistrationSingleOptions<TItem, TExtraInfo = {}> = RegistryInfo<TItem, TExtraInfo>;

export type RegistryRegistrationVariantOptions<TItem, TExtraInfo = {}> = Omit<RegistryInfo<TItem, TExtraInfo>, "name" | "withOptions"> & {
    /** optional base name for the group */
    name?: string;
    variants: RegistryVariant<TItem, TExtraInfo>[];
};

export type RegistryRegistrationOptions<TItem, TExtraInfo = {}> =
    | RegistryRegistrationSingleOptions<TItem, TExtraInfo>
    | RegistryRegistrationVariantOptions<TItem, TExtraInfo>;

export interface RegistryRegistration<TItem, TExtraInfo = {}> {
    item: TItem;
    info: RegistryInfo<TItem, TExtraInfo>;
}

function isVariantRegistration<TItem, TExtraInfo>(
    reg: RegistryRegistrationOptions<TItem, TExtraInfo>
): reg is RegistryRegistrationVariantOptions<TItem, TExtraInfo> {
    return Object.hasOwn(reg as any, "variants");
}

/**
 * Fully generic registry.
 *
 * - TItem can be anything (constructor, object, function, enum object)
 * - If TItem is a constructible class with `(opts: object, ...)`, `withOptions` is allowed and typed.
 * - If TItem is not constructible (or has non-object first arg), `withOptions` is not part of the registration options type.
 */
export class Registry<TItem, TExtraInfo = {}> {
    private byId: Map<string, RegistryRegistration<TItem, TExtraInfo>> = new Map();
    private byItem: Map<TItem, RegistryRegistration<TItem, TExtraInfo>> = new Map();
    private byCategory: Map<string, RegistryRegistration<TItem, TExtraInfo>[]> = new Map();

    getRegistrations(): RegistryRegistration<TItem, TExtraInfo>[] {
        return Array.from(this.byItem.values());
    }

    getCategories(): string[] {
        return Array.from(this.byCategory.keys());
    }

    getByCategory(category: string): RegistryRegistration<TItem, TExtraInfo>[] {
        return this.byCategory.get(category) ?? [];
    }

    getById(id: AssetID): TItem | undefined {
        return this.getRegistrationById(id)?.item;
    }

    getRegistrationById(id: AssetID): RegistryRegistration<TItem, TExtraInfo> | undefined {
        return this.byId.get(id.toString());
    }

    getRegistrationByItem(item: TItem): RegistryRegistration<TItem, TExtraInfo> | undefined {
        return this.byItem.get(item);
    }

    getId(item: TItem): AssetID | undefined {
        return this.getRegistrationByItem(item)?.info.id;
    }

    /**
     * Decorator-style registration:
     *
     * ```ts
     * registry.register({ id, name })(MyThing)
     * ```
     */
    register(registration: RegistryRegistrationOptions<TItem, TExtraInfo>) {
        return (item: TItem) => {
            this.addRegistration(item, registration);
        };
    }

    addRegistration(item: TItem, registration: RegistryRegistrationOptions<TItem, TExtraInfo>) {
        // Base registration (by id, by item)
        const baseInfo: RegistryInfo<TItem, TExtraInfo> = registration as any;

        this.byItem.set(item, { item, info: baseInfo });
        this.byId.set(baseInfo.id.toString(), { item, info: baseInfo });

        // Category index (with variants expansion)
        const category = baseInfo.category ?? "Uncategorized";
        if (!this.byCategory.has(category)) {
            this.byCategory.set(category, []);
        }

        if (isVariantRegistration(registration)) {
            for (const variant of registration.variants) {
                const info: RegistryInfo<TItem, TExtraInfo> = {
                    ...(registration as any),
                    ...(variant as any),
                };
                this.byCategory.get(category)!.push({ item, info });
            }
        } else {
            this.byCategory.get(category)!.push({ item, info: baseInfo });
        }
    }
}
