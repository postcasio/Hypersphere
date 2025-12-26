#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../../../HS.h"

namespace HS::Script::Api
{
    struct Mat4
    {
        struct Data
        {
            mat4 Value{1.0f};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Mat4)
        SCRIPT_DATA_METHODS(Data)
        static Mat4* Create(JSContext* cx);
        static Mat4* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPerspectiveProjection(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOrthographicProjection(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSet(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSTranspose(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSInverse(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSLookAt(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSScale(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSTranslate(JSContext* cx, u32 argc, JS::Value* vp);
        // New arithmetic methods: in-place operations returning this
        static bool JSMultiply(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSDivide(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSAdd(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSubtract(JSContext* cx, u32 argc, JS::Value* vp);
        // New TRS setter
        static bool JSSetFromTranslationRotationScale(JSContext* cx, u32 argc, JS::Value* vp);
        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("toArray", JSFuncToArray, 0, 0),
            JS_FN("set", JSSet, 0, 0),
            JS_FN("transpose", JSTranspose, 0, 0),
            JS_FN("inverse", JSInverse, 0, 0),
            JS_FN("lookAt", JSLookAt, 3, 0),
            JS_FN("setPerspectiveProjection", JSSetPerspectiveProjection, 4, 0),
            JS_FN("setOrthographicProjection", JSSetOrthographicProjection, 6, 0),
            JS_FN("scale", JSScale, 1, 0),
            JS_FN("translate", JSTranslate, 1, 0),
            // New arithmetic mutators
            JS_FN("multiply", JSMultiply, 1, 0),
            JS_FN("divide", JSDivide, 1, 0),
            JS_FN("add", JSAdd, 1, 0),
            JS_FN("subtract", JSSubtract, 1, 0),
            // TRS setter
            JS_FN("setFromTranslationRotationScale", JSSetFromTranslationRotationScale, 3, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
