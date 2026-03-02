#pragma once

#include "../UIWidget.h"
#include "../../../JSEngine.h"
#include "../../../JSHelper.h"
#include <string>

namespace HS::Script::Api::UI
{
    struct UITextField
    {
        struct Data
        {
            // Identifier
            std::string Id = "";
            // Stored value - can be either a string or a function (resolved at render time)
            JS::Heap<JS::Value> Value{JS::NullValue()};
            // Optional JS callback for change events
            JS::Heap<JSObject*> OnChangeCb{nullptr};
            // Optional JS callback for enter key submit events
            JS::Heap<JSObject*> OnEnterCb{nullptr};
            // Whether the text field is read-only (non-editable)
            bool ReadOnly = false;
            // Optional width for the next item (0 = unset)
            float Width = 0.0f;
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UITextField)
        SCRIPT_DATA_METHODS(Data)

        static UITextField* Create(JSContext* cx);
        static UITextField* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetValue(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetValue(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnEnter(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnEnter(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("value", JSGetValue, JSSetValue, JSPROP_ENUMERATE),
            JS_PSGS("onChange", JSGetOnChange, JSSetOnChange, JSPROP_ENUMERATE),
            JS_PSGS("onEnter", JSGetOnEnter, JSSetOnEnter, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PSGS("width", JSGetWidth, JSSetWidth, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}