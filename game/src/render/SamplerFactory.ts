// SamplerFactory.ts
// Caches Sampler instances by descriptor so multiple textures can reuse identical samplers.

export interface SamplerDescriptor {
    magFilter: Filter;
    minFilter: Filter;
    mipmapMode: SamplerMipmapMode;
    addressModeU: SamplerAddressMode;
    addressModeV: SamplerAddressMode;
    addressModeW: SamplerAddressMode;
    mipLodBias: number;
    maxAnisotropy: number;
    minLod: number;
    maxLod: number;
    borderColor: BorderColor;
    unnormalizedCoordinates: boolean;
}

export class SamplerFactory {
    private static cache: Map<string, Sampler> = new Map();

    static getSampler(desc: SamplerDescriptor): Sampler {
        const key = SamplerFactory.keyFromDesc(desc);
        let sampler = SamplerFactory.cache.get(key);
        if (!sampler) {
            sampler = new Sampler({
                name: `Sampler_${key}`,
                magFilter: desc.magFilter,
                minFilter: desc.minFilter,
                mipmapMode: desc.mipmapMode,
                addressModeU: desc.addressModeU,
                addressModeV: desc.addressModeV,
                addressModeW: desc.addressModeW,
                mipLodBias: desc.mipLodBias,
                maxAnisotropy: desc.maxAnisotropy,
                minLod: desc.minLod,
                maxLod: desc.maxLod,
                borderColor: desc.borderColor,
                unnormalizedCoordinates: desc.unnormalizedCoordinates,
            });
            SamplerFactory.cache.set(key, sampler);
        }
        return sampler;
    }

    private static keyFromDesc(desc: SamplerDescriptor): string {
        // Build a compact key from descriptor fields. Keep stable ordering.
        return [
            desc.magFilter,
            desc.minFilter,
            desc.mipmapMode,
            desc.addressModeU,
            desc.addressModeV,
            desc.addressModeW,
            desc.mipLodBias,
            desc.maxAnisotropy,
            desc.minLod,
            desc.maxLod,
            desc.borderColor,
            desc.unnormalizedCoordinates ? 1 : 0
        ].join("_");
    }

    // Optional helper: clear cache (useful for tests or when context destroyed)
    static clear() {
        SamplerFactory.cache.clear();
    }
}

