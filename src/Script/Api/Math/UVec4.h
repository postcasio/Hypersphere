#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../../../HS.h"

namespace HS::Script::Api {
    struct UVec4 {
        struct Data {
            uvec4 Value{0u, 0u, 0u, 0u};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(UVec4)
        SCRIPT_DATA_METHODS(Data)

        static UVec4* Create(JSContext* cx);
        static UVec4* Create(JSContext* cx, uvec4 value);
        static UVec4* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static void Dispose();
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters/Setters for components
        static bool JSGetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetZ(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetW(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetZ(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetW(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp); // set(x,y,z,w)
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
            JS_FN("set", JSFuncSet, 4, 0),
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
            JS_PSGS("z", JSGetZ, JSSetZ, JSPROP_ENUMERATE),
            JS_PSGS("w", JSGetW, JSSetW, JSPROP_ENUMERATE),
            JS_PSGS("r", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("g", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PSGS("b", JSGetZ, JSSetZ, JSPROP_ENUMERATE),
            JS_PSGS("a", JSGetW, JSSetW, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = {
            JS_PSG("ZERO", JSGetZERO, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("ONE", JSGetONE, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PS_END
        };

        static inline JS::PersistentRootedObject Zero{};
        static inline JS::PersistentRootedObject One{};
    };
}
