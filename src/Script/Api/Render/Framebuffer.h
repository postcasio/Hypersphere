#pragma once

#include "../../JSEngine.h"
#include "../../../Render/Framebuffer.h"

namespace HS::Script::Api
{
    struct Framebuffer
    {
        struct Data
        {
            // Keep JS references alive for returnable properties
            JS::Heap<JSObject*> RenderPassJs{nullptr};
            std::vector<JS::Heap<JSObject*>> AttachmentJs{};
            // Native engine framebuffer
            Ref<Render::Framebuffer> Native{};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Framebuffer)
        SCRIPT_DATA_METHODS(Data)

        static Framebuffer* Create(JSContext* cx);
        static Framebuffer* Create(JSContext* cx, Ref<Render::Framebuffer> fb, JS::HandleObject renderPassJs,
                                   const std::vector<JS::Heap<JSObject*>>& attachmentJs);
        static Framebuffer* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetHeight(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetLayers(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetAttachments(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetRenderPass(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("extent", JSGetExtent, JSPROP_ENUMERATE),
            JS_PSG("width", JSGetWidth, JSPROP_ENUMERATE),
            JS_PSG("height", JSGetHeight, JSPROP_ENUMERATE),
            JS_PSG("layers", JSGetLayers, JSPROP_ENUMERATE),
            JS_PSG("attachments", JSGetAttachments, JSPROP_ENUMERATE),
            JS_PSG("renderPass", JSGetRenderPass, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
