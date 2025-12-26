#include "ImGUITexture.h"

#include "Context.h"

namespace HS::Render
{
    ImGUITexture::ImGUITexture(VkDescriptorSet descriptorSet) : m_DescriptorSet(descriptorSet)
    {

    }

    ImGUITexture::~ImGUITexture()
    {
        Context::Instance().DestroyImGUITexture(*this);
    }
}
