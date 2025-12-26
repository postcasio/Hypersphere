#pragma once

#include "../../JSEngine.h"
#include "../../../Render/Shader.h"

namespace HS::Script::Api
{
    struct Shader
    {
        struct Data
        {
            Unique<Render::Shader> Native; // Own the shader module
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Shader)
        SCRIPT_DATA_METHODS(Data)

        static Shader* Create(JSContext* cx);
        static Shader* Create(JSContext* cx, Unique<Render::Shader> native);
        static Shader* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetEntryPoint(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("entryPoint", JSGetEntryPoint, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
