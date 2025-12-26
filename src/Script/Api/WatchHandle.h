#pragma once

#include "../../HS.h"
#include "../JSEngine.h"
#include "efsw/efsw.hpp"

namespace HS::Script::Api
{
    struct WatchHandle
    {
        struct Data
        {
            efsw::WatchID Id = 0;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(WatchHandle)
        SCRIPT_DATA_METHODS(Data)

        static WatchHandle* Create(JSContext* cx);
        static WatchHandle* Create(JSContext* cx, JSObject* obj);
        static WatchHandle* Create(JSContext* cx, efsw::WatchID id);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
