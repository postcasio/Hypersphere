#pragma once

#include "../../HS.h"
#include "../../Script/JSEngine.h"
#include <string>

namespace HS::Script::Api
{
    struct TextDecoder
    {
        struct TextDecoderData
        {
            std::string Encoding = "utf-8"; // currently only utf-8 supported
            bool Fatal = false;
            bool IgnoreBOM = false;
        };

        enum Slots
        {
            DataSlot = 0,
            SlotCount
        };

        SCRIPT_OBJECT(TextDecoder)
        SCRIPT_DATA_METHODS(TextDecoderData)


        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static TextDecoder* Create(JSContext* cx, JSObject* obj);
        static TextDecoder* Create(JSContext* cx);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        // JS methods
        static bool JSFuncDecode(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("decode", JSFuncDecode, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};

    };
}

