#pragma once

#include "../../HS.h"
#include "../JSEngine.h"

namespace HS::Script::Api
{
    struct Job
    {
        struct Data
        {
            JS::Heap<JSObject*> Callback{nullptr};
            int Interval = 0; // frames between calls
            int Remaining = 0; // frames until next call
            bool Repeat = false;
            bool Active = true;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Job)
        SCRIPT_DATA_METHODS(Data)

        static Job* Create(JSContext* cx);
        static Job* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncDispose(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FN("dispose", JSFuncDispose, 0, 0), JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

