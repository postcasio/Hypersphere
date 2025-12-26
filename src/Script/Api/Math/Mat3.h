#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../../../HS.h"

namespace HS::Script::Api
{
    struct Mat3
    {
        struct Data
        {
            mat3 Value{1.0f};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Mat3)
        SCRIPT_DATA_METHODS(Data)
        static Mat3* Create(JSContext* cx);
        static Mat3* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSet(JSContext* cx, u32 argc, JS::Value* vp);
        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("toArray", JSFuncToArray, 0, 0), JS_FN("set", JSSet, 0, 0), JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
