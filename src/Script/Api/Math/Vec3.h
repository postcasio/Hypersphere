#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../../../HS.h"

namespace HS::Script::Api
{
    struct Vec3
    {
        struct Data
        {
            vec3 Value{0.0f, 0.0f, 0.0f};
        };

        enum Slots { DataSlot, SlotCount };

        // Disable copying: explicitly delete copy constructor and copy assignment operator
        Vec3(const Vec3&) = delete;
        Vec3& operator=(const Vec3&) = delete;

        // Disable moving: explicitly delete move constructor and move assignment operator
        Vec3(Vec3&&) = delete;
        Vec3& operator=(Vec3&&) = delete;

        SCRIPT_OBJECT(Vec3)
        SCRIPT_DATA_METHODS(Data)

        static Vec3* Create(JSContext* cx);
        static Vec3* Create(JSContext* cx, vec3 value);
        static Vec3* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static void Dispose();
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters/Setters for components
        static bool JSGetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetZ(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetX(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetY(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetZ(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp); // set(x,y,z)
        static bool JSFuncEulerAngles(JSContext* cx, u32 argc, JS::Value* vp); // eulerAngles(quat)
        static bool JSFuncNormalize(JSContext* cx, u32 argc, JS::Value* vp); // normalize()
        // In-place arithmetic: accepts either a number (scalar) or another Vec3.
        static bool JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp); // add(v|s)
        static bool JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp); // subtract(v|s)
        static bool JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp); // multiply(v|s)
        static bool JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp); // divide(v|s)
        static bool JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp); // dot(v)
        static bool JSFuncCross(JSContext* cx, u32 argc, JS::Value* vp); // cross(v)

        // Static constant property getters (return shared constant instances)
        static bool JSGetZERO(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetONE(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetUP(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetX_AXIS(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetY_AXIS(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetZ_AXIS(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("toArray", JSFuncToArray, 0, 0),
            JS_FN("set", JSFuncSet, 3, 0),
            JS_FN("eulerAngles", JSFuncEulerAngles, 1, 0),
            JS_FN("normalize", JSFuncNormalize, 0, 0),
            JS_FN("add", JSFuncAdd, 1, 0),
            JS_FN("subtract", JSFuncSubtract, 1, 0),
            JS_FN("multiply", JSFuncMultiply, 1, 0),
            JS_FN("divide", JSFuncDivide, 1, 0),
            JS_FN("dot", JSFuncDot, 1, 0),
            JS_FN("cross", JSFuncCross, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("x", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("y", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PSGS("z", JSGetZ, JSSetZ, JSPROP_ENUMERATE),
            JS_PSGS("r", JSGetX, JSSetX, JSPROP_ENUMERATE),
            JS_PSGS("g", JSGetY, JSSetY, JSPROP_ENUMERATE),
            JS_PSGS("b", JSGetZ, JSSetZ, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {
            // No static methods; instance-only API
            JS_FS_END
        };
        static constexpr JSPropertySpec StaticProperties[] = {
            JS_PSG("ZERO", JSGetZERO, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("ONE", JSGetONE, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("UP", JSGetUP, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("X_AXIS", JSGetX_AXIS, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("Y_AXIS", JSGetY_AXIS, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PSG("Z_AXIS", JSGetZ_AXIS, JSPROP_ENUMERATE | JSPROP_PERMANENT),
            JS_PS_END
        };

        // Persistent roots for shared constant instances
        static inline JS::PersistentRootedObject Zero{};
        static inline JS::PersistentRootedObject One{};
        static inline JS::PersistentRootedObject Up{};
        static inline JS::PersistentRootedObject XAxis{};
        static inline JS::PersistentRootedObject YAxis{};
        static inline JS::PersistentRootedObject ZAxis{};
    };
}
