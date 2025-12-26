#pragma once

#include "../../HS.h"
#include "../../Script/JSEngine.h"
#include <string>

namespace HS::Script::Api
{
    struct TextEncoder
    {
        struct TextEncoderData
        {
            std::string Encoding = "utf-8"; // currently only utf-8 supported
        };

        enum Slots
        {
            DataSlot = 0,
            SlotCount
        };

        SCRIPT_OBJECT(TextEncoder)
        SCRIPT_DATA_METHODS(TextEncoderData)

        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static TextEncoder* Create(JSContext* cx, JSObject* obj);
        static TextEncoder* Create(JSContext* cx);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        // JS methods
        static bool JSFuncEncode(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("encode", JSFuncEncode, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
