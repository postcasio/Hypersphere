#pragma once

#include "UIWidget.h"
#include "../../JSEngine.h"
#include <string>

namespace HS::Script::Api::UI
{
    struct UIMenuItem
    {
        struct Data
        {
            string Label = "";
            JS::Heap<JSObject*> OnClickCb{nullptr};
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIMenuItem)
        SCRIPT_DATA_METHODS(Data)

        static UIMenuItem* Create(JSContext* cx);
        static UIMenuItem* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnClick(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnClick(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("label", JSGetLabel, JSSetLabel, JSPROP_ENUMERATE),
            JS_PSGS("onClick", JSGetOnClick, JSSetOnClick, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

