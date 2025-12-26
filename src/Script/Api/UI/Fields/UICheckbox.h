#pragma once

#include "../UIWidget.h"
#include "../../../JSEngine.h"
#include <string>

namespace HS::Script::Api::UI
{
    struct UICheckbox
    {
        struct Data
        {
            string Label = "";
            string Id = "";
            // allow checked to be a boolean or a function/value; store as a JS::Value heap
            JS::Heap<JS::Value> Checked{JS::BooleanValue(false)};
            JS::Heap<JSObject*> OnChangeCb{nullptr};
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UICheckbox)
        SCRIPT_DATA_METHODS(Data)

        static UICheckbox* Create(JSContext* cx);
        static UICheckbox* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetChecked(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetChecked(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("label", JSGetLabel, JSSetLabel, JSPROP_ENUMERATE),
            JS_PSGS("onChange", JSGetOnChange, JSSetOnChange, JSPROP_ENUMERATE),
            JS_PSGS("checked", JSGetChecked, JSSetChecked, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
