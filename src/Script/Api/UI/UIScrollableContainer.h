#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIScrollableContainer
    {
        struct Data
        {
            // Visible width in pixels. 0 means auto-size.
            float Width = 0.0f;

            // Visible height in pixels. 0 means auto-size (no scrolling)
            float Height = 0.0f;

            // When true, the next render will scroll the child to the bottom.
            bool ScrollToBottom = false;

            // Window padding stored as a JS Vec2 instance (rooted). If null, defaults to (8,8).
            JS::Heap<JSObject*> Padding{nullptr};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIScrollableContainer)
        SCRIPT_DATA_METHODS(Data)

        static UIScrollableContainer* Create(JSContext* cx);
        static UIScrollableContainer* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncScrollToBottom(JSContext* cx, u32 argc, JS::Value* vp);

        // width property accessors
        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp);

        // height property accessors
        static bool JSGetHeight(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetHeight(JSContext* cx, u32 argc, JS::Value* vp);

        // padding property accessors
        static bool JSGetPadding(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPadding(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FN("scrollToBottom", JSFuncScrollToBottom, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("width", JSGetWidth, JSSetWidth, JSPROP_ENUMERATE),
            JS_PSGS("height", JSGetHeight, JSSetHeight, JSPROP_ENUMERATE),
            JS_PSGS("padding", JSGetPadding, JSSetPadding, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
