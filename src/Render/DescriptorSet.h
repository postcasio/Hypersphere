#pragma once
#include <variant>

#include "Buffer.h"
#include "DescriptorSetLayout.h"
#include "ImageView.h"
#include "Sampler.h"

namespace HS::Render
{
    struct DescriptorSetInfo
    {
        string Name;
        Ref<DescriptorSetLayout> Layout;
    };

    struct DescriptorSetImageBinding
    {
        Ref<ImageView> ImageView;
        Ref<Sampler> Sampler;

        DescriptorSetImageBinding(const Ref<Render::ImageView>& imageView,
                                  const Ref<Render::Sampler>& sampler) : ImageView(imageView), Sampler(sampler)
        {
        }

        ~DescriptorSetImageBinding() = default;
    };

    struct DescriptorImageInfo
    {
        Ref<ImageView> ImageView;
        Ref<Sampler> Sampler;
        vk::ImageLayout ImageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
    };

    struct DescriptorBufferInfo
    {
        Ref<Buffer> Buffer;
        vk::DeviceSize Offset = 0;
        vk::DeviceSize Range = VK_WHOLE_SIZE;
    };

    struct DescriptorSetWriteInfo
    {
        vk::DescriptorType Type;
        u32 Binding = 0;
        u32 ArrayElement = 0;
        std::variant<vector<DescriptorImageInfo>, vector<DescriptorBufferInfo>> Data;
    };

    struct DescriptorSetUpdateInfo
    {
        vector<DescriptorSetWriteInfo> Writes;
    };

    class DescriptorSet
    {
    public:
        static Ref<DescriptorSet> Create(const DescriptorSetInfo& info)
        {
            return CreateRef<DescriptorSet>(info);
        }

        explicit DescriptorSet(const DescriptorSetInfo& info);
        ~DescriptorSet();

        void UpdateDescriptorSet(const DescriptorSetUpdateInfo& info);

        [[nodiscard]] string GetName() const { return m_Name; }
        [[nodiscard]] vk::DescriptorSet GetVkDescriptorSet() const { return m_DescriptorSet; }

    private:
        string m_Name;
        vk::DescriptorSet m_DescriptorSet;
        vector<Ref<void>> m_BoundResources{};
        Ref<DescriptorSetLayout> m_Layout;
    };
}
