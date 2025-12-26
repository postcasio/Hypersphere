#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../../../HS.h"

namespace HS::Script::Api {
    struct Vec2 {
        struct Data {
            vec2 Value{0.0f, 0.0f};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Vec2)
        SCRIPT_DATA_METHODS(Data)

        static Vec2* Create(JSContext* cx);
        static Vec2* Create(JSContext* cx, vec2 value);
        static Vec2* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static void Dispose();
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters/Setters for components
        static bool JSGetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetY(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp); // set(x,y)
        static bool JSFuncNormalize(JSContext* cx, u32 argc, JS::Value* vp); // normalize()
        static bool JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp); // add(v|s)
        static bool JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp); // subtract(v|s)
        static bool JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp); // multiply(v|s)
        static bool JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp); // divide(v|s)
        static bool JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp); // dot(v)

        // Static constant property getters
        static bool JSGetZERO(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetONE(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("toArray", JSFuncToArray, 0, 0),
            JS_FN("set", JSFuncSet, 2, 0),
            JS_FN("normalize", JSFuncNormalize, 0, 0),
            JS_FN("add", JSFuncAdd, 1, 0),
            JS_FN("subtract", JSFuncSubtract, 1, 0),
            JS_FN("multiply", JSFuncMultiply, 1, 0),
            JS_FN("divide", JSFuncDivide, 1, 0),
            JS_FN("dot", JSFuncDot, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("x", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("y", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PSGS("r", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("g", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PSGS("u", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("v", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {
            // No static methods; instance-only API
            JS_FS_END
        };
        static constexpr JSPropertySpec StaticProperties[] = {
            JS_PSG("ZERO", JSGetZERO, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("ONE", JSGetONE, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PS_END
        };

        // Persistent roots for ZERO and ONE instances
        static inline JS::PersistentRootedObject Zero{};
        static inline JS::PersistentRootedObject One{};
    };
}
