#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIMenuBar
    {
        struct Data
        {
            bool MainMenu = false;
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIMenuBar)
        SCRIPT_DATA_METHODS(Data)

        static UIMenuBar* Create(JSContext* cx);
        static UIMenuBar* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetMainMenu(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMainMenu(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("mainMenu", JSGetMainMenu, JSSetMainMenu, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
