#pragma once

#include "../../JSEngine.h"
#include "../../../Render/Buffer.h"

namespace HS::Script::Api
{
    struct Buffer
    {
        struct Data
        {
            Ref<Render::Buffer> Native; // underlying engine buffer
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Buffer)
        SCRIPT_DATA_METHODS(Data)

        static Buffer* Create(JSContext* cx);
        static Buffer* Create(JSContext* cx, Ref<Render::Buffer> buffer);
        static Buffer* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods exposed to JS
        static bool JSFuncUpload(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncDownload(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("upload", JSFuncUpload, 1, JSPROP_ENUMERATE),
            JS_FN("download", JSFuncDownload, 0, JSPROP_ENUMERATE),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = { JS_PS_END };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };

        static bool InitPrivateData(JSContext* cx, JSObject* obj);
    };
}
