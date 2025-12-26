#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

namespace HS::Script::Api
{
    struct SwapChain
    {
        struct Data
        {
            // Store JS callbacks to prevent GC
            JS::Heap<JSObject*> OnInvalidatedCb;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(SwapChain)
        SCRIPT_DATA_METHODS(Data)

        static SwapChain* Create(JSContext* cx);
        static SwapChain* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        // Getters
        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetHeight(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMaxImageCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetImageCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetCurrentImageIndex(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFormat(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp); // New getter for extent

        // Methods
        static bool JSFuncGetImage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncGetImageView(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncGetCurrentImage(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncGetCurrentImageView(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncOnInvalidated(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("getImage", JSFuncGetImage, 1, 0),
            JS_FN("getImageView", JSFuncGetImageView, 1, 0),
            JS_FN("getCurrentImage", JSFuncGetCurrentImage, 0, 0),
            JS_FN("getCurrentImageView", JSFuncGetCurrentImageView, 0, 0),
            JS_FN("onInvalidated", JSFuncOnInvalidated, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("width", JSGetWidth, JSPROP_ENUMERATE),
            JS_PSG("height", JSGetHeight, JSPROP_ENUMERATE),
            JS_PSG("extent", JSGetExtent, JSPROP_ENUMERATE), // Registering the extent property
            JS_PSG("maxImageCount", JSGetMaxImageCount, JSPROP_ENUMERATE),
            JS_PSG("imageCount", JSGetImageCount, JSPROP_ENUMERATE),
            JS_PSG("currentImageIndex", JSGetCurrentImageIndex, JSPROP_ENUMERATE),
            JS_PSG("format", JSGetFormat, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
