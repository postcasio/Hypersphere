#pragma once

#include "../../HS.h"
#include "../JSEngine.h"

namespace HS::Script::Api
{
    struct Console
    {
        enum Slots { SlotCount };

        SCRIPT_OBJECT(Console)

        static Console* Create(JSContext* cx);
        static Console* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncLog(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncInfo(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncWarn(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncError(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FN("log", JSFuncLog, 1, 0), JS_FN("info", JSFuncInfo, 1, 0), JS_FN("warn", JSFuncWarn, 1, 0), JS_FN("error", JSFuncError, 1, 0), JS_FS_END};
        static constexpr JSPropertySpec Properties[] = { JS_PS_END };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END };
    };
}
