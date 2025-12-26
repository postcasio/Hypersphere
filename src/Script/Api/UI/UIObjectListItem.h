#pragma once

#include "UIContainer.h"
#include "UIID.h"
#include "../../JSEngine.h"
#include "UIMenu.h"

#include <string>
#include <vector>

namespace HS::Script::Api::UI
{
    struct UIObjectListItem
    {
        struct Data
        {
            std::string Label;
            JS::Heap<JSObject*> Id{nullptr};
            // icon can be string path or UITexture instance - store as JS::Heap<JS::Value>
            JS::Heap<JS::Value> Icon{JS::UndefinedValue()};
            // details array of strings
            JS::Heap<JSObject*> Details{nullptr};
            JS::Heap<JSObject*> OnSelectCb{nullptr};

            // optional context menu (UIMenu instance)
            JS::Heap<JSObject*> ContextMenu{nullptr};

            // optional drag source fields (mirror of UIDragSource but without children)
            bool DragEnabled{false};
            std::string DragPayloadType;
            uint32_t DragFlags{0};
            std::string DragPayloadData;
            JS::Heap<JSObject*> DragOnDragCb{nullptr};
            std::string DragId;
            bool HasDragSource{false};
            // optional dragChild to render as drag preview
            JS::Heap<JSObject*> DragChild{nullptr};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIObjectListItem)
        SCRIPT_DATA_METHODS(Data)

        static UIObjectListItem* Create(JSContext* cx);
        static UIObjectListItem* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        // render takes mode argument
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetIcon(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetDetails(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDetails(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetOnSelect(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnSelect(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetDragSource(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDragSource(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetContextMenu(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetContextMenu(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("label", JSGetLabel, JSSetLabel, JSPROP_ENUMERATE),
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PSGS("icon", nullptr, JSSetIcon, JSPROP_ENUMERATE),
            JS_PSGS("details", JSGetDetails, JSSetDetails, JSPROP_ENUMERATE),
            JS_PSGS("onSelect", JSGetOnSelect, JSSetOnSelect, JSPROP_ENUMERATE),
            JS_PSGS("dragSource", JSGetDragSource, JSSetDragSource, JSPROP_ENUMERATE),
            JS_PSGS("contextMenu", JSGetContextMenu, JSSetContextMenu, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
