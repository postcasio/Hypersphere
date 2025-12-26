#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../../../HS.h"

namespace HS::Script::Api
{
    struct Quat
    {
        struct Data
        {
            quat Value = quat(1.0f, 0.0f, 0.0f, 0.0f); /* w,x,y,z */
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Quat)
        SCRIPT_DATA_METHODS(Data)
        static Quat* Create(JSContext* cx);
        static Quat* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetZ(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetW(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetZ(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetW(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSet(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSAngleAxis(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSMultiply(JSContext* cx, u32 argc, JS::Value* vp); // multiply(q)
        static bool JSSetFromEulerAngles(JSContext* cx, u32 argc, JS::Value* vp); // setFromEulerAngles(vec3)
        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("toArray", JSFuncToArray, 0, 0),
            JS_FN("set", JSSet, 0, 0),
            JS_FN("angleAxis", JSAngleAxis, 2, 0),
            JS_FN("multiply", JSMultiply, 1, 0),
            JS_FN("setFromEulerAngles", JSSetFromEulerAngles, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("x", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("y", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PSGS("z", JSGetZ, JSSetZ, JSPROP_ENUMERATE),
            JS_PSGS("w", JSGetW, JSSetW, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
