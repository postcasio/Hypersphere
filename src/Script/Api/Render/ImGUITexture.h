#pragma once

#include "../../JSEngine.h"
#include "../../../Render/ImGUITexture.h"

namespace HS::Script::Api
{
    struct ImGUITexture
    {
        struct Data
        {
            // Keep JS references to sampler and imageView alive
            JS::Heap<JSObject*> Sampler;
            JS::Heap<JSObject*> ImageView;
            // Native engine ImGUITexture
            Ref<Render::ImGUITexture> Native;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(ImGUITexture)
        SCRIPT_DATA_METHODS(Data)

        static ImGUITexture* Create(JSContext* cx);
        static ImGUITexture* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Opaque wrapper: no methods or properties
        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
