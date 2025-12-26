#pragma once

#include "../../JSEngine.h"
#include "../../../Render/VertexBufferLayout.h"

namespace HS::Script::Api
{
    struct VertexBufferLayout
    {
        struct Data
        {
            Render::VertexBufferLayout Native; // store by value
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(VertexBufferLayout)
        SCRIPT_DATA_METHODS(Data)

        static VertexBufferLayout* Create(JSContext* cx);
        static VertexBufferLayout* Create(JSContext* cx, const Render::VertexBufferLayout& native);
        static VertexBufferLayout* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetStride(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetElements(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFloatCount(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("stride", JSGetStride, JSPROP_ENUMERATE),
            JS_PSG("elements", JSGetElements, JSPROP_ENUMERATE),
            JS_PSG("floatCount", JSGetFloatCount, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
