#pragma once

#include "../../HS.h"
#include "../JSEngine.h"

namespace HS::Script::Api
{
    struct File
    {
        struct Data
        {
            FILE* Handle{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(File)
        SCRIPT_DATA_METHODS(Data)

        static File* Create(JSContext* cx);
        static File* Create(JSContext* cx, FILE* handle);
        static File* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSFuncRead(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncReadAll(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncWrite(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncClose(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncEof(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("read", JSFuncRead, 1, 0),
            JS_FN("readAll", JSFuncReadAll, 0, 0),
            JS_FN("write", JSFuncWrite, 1, 0),
            JS_FN("close", JSFuncClose, 0, 0),
            JS_FN("eof", JSFuncEof, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = { JS_PS_END };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };
    };
}

