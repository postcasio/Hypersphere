// filepath: /Users/dominic/CLionProjects/Hypersphere/src/Script/Api/UI/UIMenu.h
#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIMenu
    {
        struct Data
        {
            // Label for the menu
            std::string Label = "";
            // optional UIID id
            JS::Heap<JSObject*> Id = JS::Heap<JSObject*>{nullptr};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIMenu)
        SCRIPT_DATA_METHODS(Data)

        static UIMenu* Create(JSContext* cx);
        static UIMenu* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // label property
        static bool JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp);

        // id property (optional UIID)
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("label", JSGetLabel, JSSetLabel, JSPROP_ENUMERATE),
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
