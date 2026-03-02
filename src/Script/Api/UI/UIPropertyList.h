#pragma once

#include "UIContainer.h"
#include "UIID.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIPropertyList
    {
        struct Data
        {
            std::string Heading;
            JS::Heap<JSObject*> Id{nullptr};
            bool Expanded{false};
            // Optional JS callback when expanded state changes
            JS::Heap<JSObject*> OnChangeCb{nullptr};
            // Optional JS callback when the heading label is clicked/selected
            JS::Heap<JSObject*> OnSelectCb{nullptr};
            // Optional Field widget to render in the heading's second column
            JS::Heap<JSObject*> FieldWidget{nullptr};

            // UIPropertyItem-style selection support for the heading label
            bool Selectable{false};
            // Can be a boolean or a callable that resolves to truthy/falsey
            JS::Heap<JS::Value> Selected{JS::BooleanValue(false)};

            // Optional: when true, the Value column uses WidthStretch (no fixed width)
            bool Inline{false};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIPropertyList)
        SCRIPT_DATA_METHODS(Data)

        static UIPropertyList* Create(JSContext* cx);
        static UIPropertyList* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetHeading(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetHeading(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetExpanded(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetExpanded(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetOnSelect(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnSelect(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFieldWidget(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFieldWidget(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetSelectable(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetSelectable(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetSelected(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetSelected(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetInline(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetInline(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("heading", JSGetHeading, JSSetHeading, JSPROP_ENUMERATE),
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PSGS("expanded", JSGetExpanded, JSSetExpanded, JSPROP_ENUMERATE),
            JS_PSGS("onChange", JSGetOnChange, JSSetOnChange, JSPROP_ENUMERATE),
            JS_PSGS("onSelect", JSGetOnSelect, JSSetOnSelect, JSPROP_ENUMERATE),
            JS_PSGS("fieldWidget", JSGetFieldWidget, JSSetFieldWidget, JSPROP_ENUMERATE),
            JS_PSGS("selectable", JSGetSelectable, JSSetSelectable, JSPROP_ENUMERATE),
            JS_PSGS("selected", JSGetSelected, JSSetSelected, JSPROP_ENUMERATE),
            JS_PSGS("inline", JSGetInline, JSSetInline, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
