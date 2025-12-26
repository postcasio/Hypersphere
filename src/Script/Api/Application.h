#pragma once

#include "Window.h"
#include "../JSEngine.h"

namespace HS::Script::Api
{
    struct Application
    {
        struct Data
        {
            JS::Heap<JSObject*> Window {nullptr};
            JS::Heap<JSObject*> RenderContext {nullptr};
            JS::Heap<JSObject*> OnRenderCb {nullptr};
            JS::Heap<JSObject*> OnUpdateCb {nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Application)
        SCRIPT_DATA_METHODS(Data)

        static Application* Create(JSContext* cx);
        // Added overload to initialize from an existing JSObject
        static Application* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetRenderContext(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetWindow(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods to register callbacks
        static bool JSFuncOnRender(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncOnUpdate(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("onRender", JSFuncOnRender, 1, 0),
            JS_FN("onUpdate", JSFuncOnUpdate, 1, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("renderContext", JSGetRenderContext, JSPROP_ENUMERATE),
            JS_PSG("window", JSGetWindow, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END };

    };
}
