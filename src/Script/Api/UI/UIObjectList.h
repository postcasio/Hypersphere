#pragma once

#include "UIContainer.h"
#include "UIID.h"
#include "../../JSEngine.h"

#include <vector>
#include <string>

namespace HS::Script::Api::UI
{
    struct UIObjectList
    {
        struct Column
        {
            std::string Header;
            float Width = 0.0f; // 0 means stretch
        };

        struct Data
        {
            JS::Heap<JSObject*> Id{nullptr};
            int Mode = 0; // 0=Icons,1=List,2=Details
            HS::uvec2 IconSize{64,64};
            std::vector<Column> Columns;
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIObjectList)
        SCRIPT_DATA_METHODS(Data)

        static UIObjectList* Create(JSContext* cx);
        static UIObjectList* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMode(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMode(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetIconSize(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetIconSize(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetColumns(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetColumns(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PSGS("mode", JSGetMode, JSSetMode, JSPROP_ENUMERATE),
            JS_PSGS("iconSize", JSGetIconSize, JSSetIconSize, JSPROP_ENUMERATE),
            JS_PSGS("columns", JSGetColumns, JSSetColumns, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

