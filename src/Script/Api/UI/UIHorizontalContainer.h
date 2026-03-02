#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

#include <string>

namespace HS::Script::Api::UI
{
    struct UIHorizontalContainer
    {
        struct Data
        {
            std::string Id; // optional ImGui ID scope for this container
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIHorizontalContainer)
        SCRIPT_DATA_METHODS(Data)

        static UIHorizontalContainer* Create(JSContext* cx);
        static UIHorizontalContainer* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Properties
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

