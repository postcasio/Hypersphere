#pragma once

#include "../UIWidget.h"
#include "../../../JSEngine.h"
#include <string>
#include <vector>
#include <utility>

namespace HS::Script::Api::UI
{
    struct UISelectField
    {
        struct Data
        {
            std::string Id = "";
            // Each option is a tuple: [value, label]. value is an arbitrary JS value, label is a string.
            std::vector<std::pair<JS::Heap<JS::Value>, std::string>> Options;
            i32 SelectedIndex = -1;
            // Callback that receives the selected index
            JS::Heap<JSObject*> OnChangeIndexCb{nullptr};
            // Callback that receives the selected value
            JS::Heap<JSObject*> OnChangeValueCb{nullptr};
            // Optional width for the next item (0 = unset)
            float Width = 0.0f;
            // Optional value: either a JS value or a callable returning a value. Resolved at render time.
            JS::Heap<JS::Value> Value{JS::UndefinedValue()};
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UISelectField)
        SCRIPT_DATA_METHODS(Data)

        static UISelectField* Create(JSContext* cx);
        static UISelectField* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetOptions(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOptions(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetSelectedIndex(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetSelectedIndex(JSContext* cx, u32 argc, JS::Value* vp);

        // Index-based onChange (existing behavior)
        static bool JSGetOnChangeIndex(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChangeIndex(JSContext* cx, u32 argc, JS::Value* vp);
        // Value-based onChange (new): receives the selected value as argument
        static bool JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp);

        // Value property: getter returns the currently selected option's value; setter finds the option with the same value and updates selectedIndex
        static bool JSGetValue(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetValue(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("options", JSGetOptions, JSSetOptions, JSPROP_ENUMERATE),
            JS_PSGS("selectedIndex", JSGetSelectedIndex, JSSetSelectedIndex, JSPROP_ENUMERATE),
            JS_PSGS("value", JSGetValue, JSSetValue, JSPROP_ENUMERATE),
            JS_PSGS("onChangeIndex", JSGetOnChangeIndex, JSSetOnChangeIndex, JSPROP_ENUMERATE),
            JS_PSGS("onChange", JSGetOnChange, JSSetOnChange, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
