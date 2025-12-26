#pragma once

#include <subprocess.h>

#include "../../HS.h"
#include "../JSEngine.h"
#include <vector>

namespace HS::Script::Api
{
    struct Subprocess
    {
        struct Data
        {
            // opaque subprocess handle from subprocess.h
            subprocess_s Proc{};
            bool Running{false};

            JS::Heap<JSObject*> StdIn{nullptr};
            JS::Heap<JSObject*> StdOut{nullptr};
            JS::Heap<JSObject*> StdErr{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Subprocess)
        SCRIPT_DATA_METHODS(Data)

        static Subprocess* Create(JSContext* cx);
        static Subprocess* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncJoin(JSContext* cx, u32 argc, JS::Value* vp);

        // getters/setters for stdio objects
        static bool JSGetStdIn(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetStdIn(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetStdOut(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetStdOut(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetStdErr(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetStdErr(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("join", JSFuncJoin, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("stdin", JSGetStdIn, JSSetStdIn, JSPROP_ENUMERATE),
            JS_PSGS("stdout", JSGetStdOut, JSSetStdOut, JSPROP_ENUMERATE),
            JS_PSGS("stderr", JSGetStdErr, JSSetStdErr, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
