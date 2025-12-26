#pragma once

#include "../../HS.h"
#include "../JSEngine.h"

namespace HS::Script::Api
{
    struct Window
    {
        enum Slots { SlotCount };

        SCRIPT_OBJECT(Window)

        static Window* Create(JSContext* cx);
        static Window* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp);

        // File dialog helpers
        static bool JSFuncOpenFileDialog(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncSaveFileDialog(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("openFileDialog", JSFuncOpenFileDialog, 1, 0),
            JS_FN("saveFileDialog", JSFuncSaveFileDialog, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("title", JSGetTitle, JSSetTitle, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END };


    };
}
