#pragma once

#include "../UIWidget.h"
#include "../../../JSEngine.h"
#include "../../../JSHelper.h"

namespace HS::Script::Api::UI
{
    struct UIFloatField
    {
        struct Data
        {
            string Id = "";
            JS::Heap<JS::Value> Value{JS::DoubleValue(0.0)};
            f32 Min = -FLT_MAX;
            f32 Max = FLT_MAX;
            f32 Step = 0.1f;
            bool Drag = false;
            JS::Heap<JSObject*> OnChangeCb{nullptr};
            // Whether the field is read-only (non-editable)
            bool ReadOnly = false;
            // Optional width for the next item (0 = unset)
            float Width = 0.0f;
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIFloatField)
        SCRIPT_DATA_METHODS(Data)

        static UIFloatField* Create(JSContext* cx);
        static UIFloatField* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetValue(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetValue(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetMin(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMin(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMax(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMax(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetStep(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetStep(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetDrag(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDrag(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("value", JSGetValue, JSSetValue, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PSGS("min", JSGetMin, JSSetMin, JSPROP_ENUMERATE),
            JS_PSGS("max", JSGetMax, JSSetMax, JSPROP_ENUMERATE),
            JS_PSGS("step", JSGetStep, JSSetStep, JSPROP_ENUMERATE),
            JS_PSGS("drag", JSGetDrag, JSSetDrag, JSPROP_ENUMERATE),
            JS_PSGS("width", JSGetWidth, JSSetWidth, JSPROP_ENUMERATE),
            JS_PSGS("onChange", JSGetOnChange, JSSetOnChange, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
