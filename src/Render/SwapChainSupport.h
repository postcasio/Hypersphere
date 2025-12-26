#pragma once

#include "Vulkan.h"

namespace HS::Render
{
    struct SwapChainSupportDetails
    {
        vk::SurfaceCapabilitiesKHR Capabilities;
        vector<vk::SurfaceFormatKHR> Formats;
        vector<vk::PresentModeKHR> PresentModes;
    };
}
