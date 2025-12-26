#pragma once

#include "../../JSEngine.h"
#include "../../../Render/RenderPass.h"

namespace HS::Script::Api
{
    struct RenderPass
    {
        struct Data
        {
            Ref<Render::RenderPass> Native;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(RenderPass)
        SCRIPT_DATA_METHODS(Data)

        static RenderPass* Create(JSContext* cx);
        static RenderPass* Create(JSContext* cx, Ref<Render::RenderPass> rp);
        static RenderPass* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetAttachments(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static constexpr JSFunctionSpec Methods[] = { JS_FS_END };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("attachments", JSGetAttachments, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };
    };
}
