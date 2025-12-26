#pragma once

#include "../../HS.h"
#include "../JSEngine.h"

namespace HS::Script::Api
{
    struct Dispatch
    {
        struct Data
        {
            std::vector<JS::Heap<JSObject*>> Jobs{};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Dispatch)
        SCRIPT_DATA_METHODS(Data)

        static Dispatch* Create(JSContext* cx);
        static Dispatch* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Instance JS methods
        static bool JSFuncAfter(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRepeat(JSContext* cx, u32 argc, JS::Value* vp);

        // Native method: process pending jobs for one frame. This is not exposed to JS.
        // Uses the stored singleton dispatch instance.
        static void ProcessFrame(JSContext* cx);

        // Store the singleton dispatch object so C++ can reference it without passing it around.
        static inline JS::PersistentRootedObject Instance{};

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("after", JSFuncAfter, 2, 0),
            JS_FN("repeat", JSFuncRepeat, 2, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
