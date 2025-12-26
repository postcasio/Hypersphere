#pragma once

#include "../../JSEngine.h"
#include "../../../Render/CommandBuffer.h"

namespace HS::Script::Api
{
    struct CommandBuffer
    {
        struct Data {
            Ref<Render::CommandBuffer> Native; // hold a Ref to native command buffer
        };
        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(CommandBuffer)
        SCRIPT_DATA_METHODS(Data)

        static CommandBuffer* Create(JSContext* cx);
        static CommandBuffer* Create(JSContext* cx, Ref<Render::CommandBuffer> native);
        static CommandBuffer* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        // Methods operating on the stored native command buffer
        static bool JSFuncBegin(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncEnd(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBeginRenderPass(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncEndRenderPass(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBindPipeline(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBindDynamicPipeline(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBindComputePipeline(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncSetViewport(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncSetScissor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBindVertexBuffer(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBindIndexBuffer(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncDraw(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncDrawIndexed(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncDrawFullscreenTriangle(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncCopyBufferToImage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncCopyImageToBuffer(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBlitImage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBeginRendering(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncEndRendering(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBindDescriptorSets(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncPushConstants(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncPipelineBarrier(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("begin", JSFuncBegin, 0, JSPROP_ENUMERATE),
            JS_FN("end", JSFuncEnd, 0, JSPROP_ENUMERATE),
            JS_FN("beginRenderPass", JSFuncBeginRenderPass, 2, JSPROP_ENUMERATE),
            JS_FN("endRenderPass", JSFuncEndRenderPass, 0, JSPROP_ENUMERATE),
            JS_FN("bindPipeline", JSFuncBindPipeline, 1, JSPROP_ENUMERATE),
            JS_FN("bindDynamicPipeline", JSFuncBindDynamicPipeline, 1, JSPROP_ENUMERATE),
            JS_FN("bindComputePipeline", JSFuncBindComputePipeline, 1, JSPROP_ENUMERATE),
            JS_FN("setViewport", JSFuncSetViewport, 2, JSPROP_ENUMERATE),
            JS_FN("setScissor", JSFuncSetScissor, 2, JSPROP_ENUMERATE),
            JS_FN("bindVertexBuffer", JSFuncBindVertexBuffer, 1, JSPROP_ENUMERATE),
            JS_FN("bindIndexBuffer", JSFuncBindIndexBuffer, 1, JSPROP_ENUMERATE),
            JS_FN("draw", JSFuncDraw, 1, JSPROP_ENUMERATE),
            JS_FN("drawIndexed", JSFuncDrawIndexed, 1, JSPROP_ENUMERATE),
            JS_FN("drawFullscreenTriangle", JSFuncDrawFullscreenTriangle, 0, JSPROP_ENUMERATE),
            JS_FN("copyBufferToImage", JSFuncCopyBufferToImage, 2, JSPROP_ENUMERATE),
            JS_FN("copyImageToBuffer", JSFuncCopyImageToBuffer, 2, JSPROP_ENUMERATE),
            JS_FN("blitImage", JSFuncBlitImage, 1, JSPROP_ENUMERATE),
            // New dynamic rendering entries
            JS_FN("beginRendering", JSFuncBeginRendering, 1, JSPROP_ENUMERATE),
            JS_FN("endRendering", JSFuncEndRendering, 0, JSPROP_ENUMERATE),
            // New descriptor set binding
            JS_FN("bindDescriptorSets", JSFuncBindDescriptorSets, 1, JSPROP_ENUMERATE),
            // Push constants (options object)
            JS_FN("pushConstants", JSFuncPushConstants, 1, JSPROP_ENUMERATE),
            // Pipeline barrier (options object)
            JS_FN("pipelineBarrier", JSFuncPipelineBarrier, 1, JSPROP_ENUMERATE),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = { JS_PS_END };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };
    };
}
