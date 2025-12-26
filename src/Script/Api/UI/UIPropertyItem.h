#pragma once

#include "UIContainer.h"
#include "UIID.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIPropertyItem
    {
        struct Data
        {
            std::string Label;
            JS::Heap<JSObject*> Id{nullptr};
            bool FullWidth{false};
            bool Selectable{false};
            JS::Heap<JS::Value> Selected{JS::BooleanValue(false)};
            JS::Heap<JSObject*> OnSelectCb{nullptr};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIPropertyItem)
        SCRIPT_DATA_METHODS(Data)

        static UIPropertyItem* Create(JSContext* cx);
        static UIPropertyItem* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFullWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFullWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetSelectable(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetSelectable(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetSelected(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetSelected(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetOnSelect(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnSelect(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("label", JSGetLabel, JSSetLabel, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PSGS("fullWidth", JSGetFullWidth, JSSetFullWidth, JSPROP_ENUMERATE),
            JS_PSGS("selectable", JSGetSelectable, JSSetSelectable, JSPROP_ENUMERATE),
            JS_PSGS("selected", JSGetSelected, JSSetSelected, JSPROP_ENUMERATE),
            JS_PSGS("onSelect", JSGetOnSelect, JSSetOnSelect, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
