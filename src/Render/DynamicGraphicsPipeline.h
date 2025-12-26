#pragma once

#include "PipelineLayout.h"
#include "Shader.h"
#include "VertexBufferLayout.h"
#include "Vulkan.h"

namespace HS::Render
{
    struct DynamicPipelineInfo
    {
        string Name;

        vector<PipelineAttachmentInfo> ColorAttachments = {};
        vk::Format DepthAttachmentFormat = vk::Format::eUndefined;
        vk::Format StencilAttachmentFormat = vk::Format::eUndefined;

        optional<VertexBufferLayout> VertexBufferLayout;
        Ref<PipelineLayout> PipelineLayout;

        vector<PipelineShaderStageInfo> ShaderStages = {};
        vk::PolygonMode PolygonMode = vk::PolygonMode::eFill;
        vk::CullModeFlags CullMode = vk::CullModeFlagBits::eNone;
        bool DepthTestEnable = false;
        bool DepthWriteEnable = false;
        vk::CompareOp DepthCompareOp = vk::CompareOp::eLessOrEqual;
    };

    class DynamicGraphicsPipeline
    {
    public:
        static Ref<DynamicGraphicsPipeline> Create(const DynamicPipelineInfo& info)
        {
            return CreateRef<DynamicGraphicsPipeline>(info);
        }

        explicit DynamicGraphicsPipeline(const DynamicPipelineInfo& info);
        ~DynamicGraphicsPipeline();

        [[nodiscard]] string GetName() const { return m_Name; }
        [[nodiscard]] vk::Pipeline GetVkPipeline() const { return m_VkPipeline; }
        [[nodiscard]] Ref<PipelineLayout> GetPipelineLayout() const { return m_PipelineLayout; }

    private:
        string m_Name;
        vk::Pipeline m_VkPipeline;
        Ref<PipelineLayout> m_PipelineLayout;
    };
}
