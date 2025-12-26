#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

namespace HS::Script::Api
{
    struct RenderContext
    {
        struct Data
        {
            JS::Heap<JSObject*> SwapChain;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(RenderContext)
        SCRIPT_DATA_METHODS(Data)

        static RenderContext* Create(JSContext* cx);
        static RenderContext* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetSwapChain(JSContext* cx, u32 argc, JS::Value* vp);
        // Expose current frame's command buffer to JS
        static bool JSFuncGetCurrentCommandBuffer(JSContext* cx, u32 argc, JS::Value* vp);
        // Return an Image wrapper for use with ImGui
        static bool JSFuncGetImGuiImage(JSContext* cx, u32 argc, JS::Value* vp);
        // Render ImGui draw data into the provided CommandBuffer
        static bool JSFuncRenderImGui(JSContext* cx, u32 argc, JS::Value* vp);
        // Submit a one-shot CommandBuffer immediately
        static bool JSFuncSubmitImmediateCommands(JSContext* cx, u32 argc, JS::Value* vp);
        // Get the display scale factor
        static bool JSGetDisplayScale(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("getCurrentCommandBuffer", JSFuncGetCurrentCommandBuffer, 0, JSPROP_ENUMERATE),
            JS_FN("getImGuiImage", JSFuncGetImGuiImage, 0, JSPROP_ENUMERATE),
            JS_FN("renderImGui", JSFuncRenderImGui, 1, JSPROP_ENUMERATE),
            JS_FN("submitImmediateCommands", JSFuncSubmitImmediateCommands, 1, JSPROP_ENUMERATE),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("swapChain", JSGetSwapChain, JSPROP_ENUMERATE),
            JS_PSG("displayScale", JSGetDisplayScale, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
