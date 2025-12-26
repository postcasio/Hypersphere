#pragma once

#include "../../JSEngine.h"
#include "../../../Render/Image.h"

namespace HS::Script::Api
{
    struct Image
    {
        struct Data
        {
            Ref<Render::Image> Native; // underlying engine image
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Image)
        SCRIPT_DATA_METHODS(Data)

        static Image* Create(JSContext* cx);
        static Image* Create(JSContext* cx, Ref<Render::Image> image);
        static Image* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters for ImageInfo fields
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMipLevels(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetLayers(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFormat(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetType(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetUsage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        
        static bool JSFuncUpload(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncGenerateMipmaps(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("upload", JSFuncUpload, 1, JSPROP_ENUMERATE),
            JS_FN("generateMipmaps", JSFuncGenerateMipmaps, 1, JSPROP_ENUMERATE),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("extent", JSGetExtent, JSPROP_ENUMERATE),
            JS_PSG("mipLevels", JSGetMipLevels, JSPROP_ENUMERATE),
            JS_PSG("layers", JSGetLayers, JSPROP_ENUMERATE),
            JS_PSG("format", JSGetFormat, JSPROP_ENUMERATE),
            JS_PSG("type", JSGetType, JSPROP_ENUMERATE),
            JS_PSG("usage", JSGetUsage, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
