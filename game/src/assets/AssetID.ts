export class AssetID {
    value: string;

    constructor(value?: string) {
        this.value = value ?? crypto.randomUUID();
    }

    equals(other: AssetID): boolean {
        return this.value === other.value;
    }

    toString(): string {
        return this.value;
    }

    isNull(): boolean {
        return this.equals(AssetID.Null);
    }

    static Null = new AssetID("00000000-0000-0000-0000-000000000000");
}