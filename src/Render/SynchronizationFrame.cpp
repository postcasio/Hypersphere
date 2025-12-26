#include "SynchronizationFrame.h"

namespace HS::Render
{
    SynchronizationFrame::SynchronizationFrame()
    {
        m_ImageAvailableSemaphore = Semaphore::Create("ImageAvailableSemaphore");
        m_RenderFinishedSemaphore = Semaphore::Create("RenderFinishedSemaphore");
        m_InFlightFence = Fence::Create("InFlightFence", vk::FenceCreateFlagBits::eSignaled);
        // Use shared ownership for the command buffer now
        m_CommandBuffer = CommandBuffer::Create();
    }
}
