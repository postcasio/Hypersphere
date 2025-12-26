#pragma once

#include "../../JSEngine.h"
#include "../../../Render/ImageView.h"

namespace HS::Script::Api
{
    struct ImageView
    {
        struct Data
        {
            // Keep the JS Image object alive and accessible from JS
            JS::Heap<JSObject*> Image;
            // Native engine image view
            Ref<Render::ImageView> Native;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(ImageView)
        SCRIPT_DATA_METHODS(Data)

        static ImageView* Create(JSContext* cx);
        static ImageView* Create(JSContext* cx, Ref<Render::ImageView> imageView, JS::HandleObject imageJsObj);
        static ImageView* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFormat(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetImage(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("format", JSGetFormat, JSPROP_ENUMERATE),
            JS_PSG("image", JSGetImage, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
