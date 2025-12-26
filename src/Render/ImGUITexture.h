#pragma once
#include "Vulkan.h"
#include "../HS.h"

namespace HS::Render
{
    class ImGUITexture
    {
    public:
        ImGUITexture(VkDescriptorSet descriptorSet);
        ~ImGUITexture();

        static Ref<ImGUITexture> Create(VkDescriptorSet descriptorSet)
        {
            return CreateRef<ImGUITexture>(descriptorSet);
        }

        [[nodiscard]] VkDescriptorSet GetDescriptorSet() const { return m_DescriptorSet; }

    private:
        VkDescriptorSet m_DescriptorSet;
    };
}
