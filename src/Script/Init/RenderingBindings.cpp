#include "Bindings.h"

#include "../Api/Render/RenderContext.h"
#include "../Api/Render/SwapChain.h"
#include "../Api/Render/Image.h"
#include "../Api/Render/ImageView.h"
#include "../Api/Render/RenderPass.h"
#include "../Api/Render/Framebuffer.h"
#include "../Api/Render/DescriptorSetLayout.h"
#include "../Api/Render/PipelineLayout.h"
#include "../Api/Render/GraphicsPipeline.h"
#include "../Api/Render/DynamicGraphicsPipeline.h"
#include "../Api/Render/ComputePipeline.h"
#include "../Api/Render/VertexBufferLayout.h"
#include "../Api/Render/Shader.h"
#include "../Api/Render/CommandBuffer.h"
#include "../Api/Render/Sampler.h"
#include "../Api/Render/Buffer.h"
#include "../Api/Render/DescriptorSet.h"
#include "../Api/Render/ImGUITexture.h"
#include "../Api/FileSystem.h"

namespace HS::Script
{
    void InitializeRenderingBindings(JSContext* cx, JS::RootedObject& global)
    {
        Api::RenderContext::Initialize(cx, global);
        Api::SwapChain::Initialize(cx, global);
        Api::Image::Initialize(cx, global);
        Api::ImageView::Initialize(cx, global);
        Api::RenderPass::Initialize(cx, global);
        Api::Framebuffer::Initialize(cx, global);
        Api::DescriptorSetLayout::Initialize(cx, global);
        Api::PipelineLayout::Initialize(cx, global);
        Api::GraphicsPipeline::Initialize(cx, global);
        Api::DynamicGraphicsPipeline::Initialize(cx, global);
        Api::ComputePipeline::Initialize(cx, global);
        Api::VertexBufferLayout::Initialize(cx, global);
        Api::Shader::Initialize(cx, global);
        Api::CommandBuffer::Initialize(cx, global);
        Api::FileSystem::Initialize(cx, global);
        Api::Sampler::Initialize(cx, global);
        Api::Buffer::Initialize(cx, global);
        Api::DescriptorSet::Initialize(cx, global);
        Api::ImGUITexture::Initialize(cx, global);
    }

    void DisposeRenderingBindings()
    {
        // No-op: individual Dispose functions handled where necessary.
        // Keep for symmetry and future resource cleanup.
    }
}
