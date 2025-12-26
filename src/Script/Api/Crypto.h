#pragma once

#include "../JSEngine.h"
#include "../JSHelper2.h"

namespace HS::Script::Api
{
    struct Crypto
    {
        enum Slots { SlotCount };

        SCRIPT_OBJECT(Crypto)

        static Crypto* Create(JSContext* cx);
        static Crypto* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncGetRandomValues(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRandomUUID(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("getRandomValues", JSFuncGetRandomValues, 1, 0),
            JS_FN("randomUUID", JSFuncRandomUUID, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = { JS_PS_END };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };
    };
}

