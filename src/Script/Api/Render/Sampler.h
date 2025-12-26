#pragma once

#include "../../JSEngine.h"
#include "../../../Render/Sampler.h"

namespace HS::Script::Api
{
    struct Sampler
    {
        struct Data
        {
            Ref<Render::Sampler> Native; // underlying engine sampler
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(Sampler)
        SCRIPT_DATA_METHODS(Data)

        static Sampler* Create(JSContext* cx);
        static Sampler* Create(JSContext* cx, Ref<Render::Sampler> sampler);
        static Sampler* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
