#pragma once

#include "../../HS.h"
#include "../JSEngine.h"

#include "../../FileWatcher.h"

namespace HS::Script::Api
{
    struct FileWatcher
    {
        struct Data
        {
            Ref<HS::FileWatcher> Watcher{};
            JS::Heap<JSObject*> OnEvent{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(FileWatcher)
        SCRIPT_DATA_METHODS(Data)

        static FileWatcher* Create(JSContext* cx);
        static FileWatcher* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncAddWatch(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRemoveWatch(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncStart(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncProcessEvents(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetOnEvent(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnEvent(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("addWatch", JSFuncAddWatch, 2, 0),
            JS_FN("removeWatch", JSFuncRemoveWatch, 1, 0),
            JS_FN("start", JSFuncStart, 0, 0),
            JS_FN("processEvents", JSFuncProcessEvents, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("onEvent", JSGetOnEvent, JSSetOnEvent, 0),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

