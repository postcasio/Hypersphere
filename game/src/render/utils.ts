import {Texture} from "../assets";

export function UPDATE_UNIFORM_BUFFER(binding: number, buffer: Buffer): DescriptorSetWrite {
    return {
        binding,
        type: DescriptorType.eUniformBuffer,
        data: [
            { buffer }
        ]
    };
}

export function UPDATE_COMBINED_IMAGE_SAMPLER(binding: number, texture: Texture, sampler?: Sampler): DescriptorSetWrite {
    return {
        binding,
        type: DescriptorType.eCombinedImageSampler,
        data: [
            {
                imageView: texture.imageView,
                sampler: sampler ?? texture.sampler
            }
        ]
    };
}

export function DESCRIPTOR_SET_BINDING(binding: number, descriptorCount: number, descriptorType: DescriptorType, stageFlags: ShaderStage): DescriptorSetLayoutBindingInit {
    return {
        binding,
        descriptorType,
        descriptorCount,
        stageFlags
    }
}

export function calculateMipLevels(extent: UVec3 | UVec2): number {
    return Math.floor(Math.log2(Math.max(extent.x, extent.y))) + 1;
}