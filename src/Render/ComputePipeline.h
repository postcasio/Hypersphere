#pragma once

#include "PipelineLayout.h"
#include "Shader.h"
#include "Vulkan.h"

namespace HS::Render
{
    struct ComputePipelineInfo
    {
        string Name;

        Ref<PipelineLayout> PipelineLayout;
        PipelineShaderStageInfo ShaderStage;

        // Optional specialization constants for the compute shader.
        vk::SpecializationInfo* SpecializationInfo = nullptr;
    };

    class ComputePipeline
    {
    public:
        static Ref<ComputePipeline> Create(const ComputePipelineInfo& info)
        {
            return CreateRef<ComputePipeline>(info);
        }

        explicit ComputePipeline(const ComputePipelineInfo& info);
        ~ComputePipeline();

        [[nodiscard]] string GetName() const { return m_Name; }
        [[nodiscard]] vk::Pipeline GetVkPipeline() const { return m_VkPipeline; }
        [[nodiscard]] Ref<PipelineLayout> GetPipelineLayout() const { return m_PipelineLayout; }

    private:
        string m_Name;
        vk::Pipeline m_VkPipeline{};
        Ref<PipelineLayout> m_PipelineLayout;
    };
}

