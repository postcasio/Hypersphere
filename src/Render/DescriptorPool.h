#pragma once

#include "CommandPool.h"
#include "../HS.h"

namespace HS::Render
{
    struct DescriptorPoolInfo
    {
        string Name;
        u32 MaxSets;
        vector<vk::DescriptorPoolSize> PoolSizes;
        vk::DescriptorPoolCreateFlags Flags{};
    };

    class DescriptorPool
    {
    public:
        static Unique<DescriptorPool> Create(const DescriptorPoolInfo& info)
        {
            return CreateUnique<DescriptorPool>(info);
        }

        explicit DescriptorPool(const DescriptorPoolInfo& info);
        ~DescriptorPool();

        [[nodiscard]] const string& GetName() const { return m_Name; }
        [[nodiscard]] vk::DescriptorPool GetVkDescriptorPool() const { return m_VkDescriptorPool; }

    private:
        string m_Name;
        vk::DescriptorPool m_VkDescriptorPool;
    };
}
