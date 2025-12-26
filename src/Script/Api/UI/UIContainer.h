#pragma once

#include "UIWidget.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIContainer
    {
        struct Data
        {
            // Store children as a JS array object so it's directly exposed to script.
            JS::Heap<JSObject*> Children;

            Data() : Children(nullptr)
            {
            }
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIContainer)
        SCRIPT_DATA_METHODS(Data)

        static UIContainer* Create(JSContext* cx);
        static UIContainer* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetChildren(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetChildren(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("children", JSGetChildren, JSSetChildren, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
