#pragma once

#include "../../JSEngine.h"
#include "../../../Render/DescriptorSetLayout.h"

namespace HS::Script::Api
{
    struct DescriptorSetLayout
    {
        struct Data
        {
            Ref<Render::DescriptorSetLayout> Native;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(DescriptorSetLayout)
        SCRIPT_DATA_METHODS(Data)

        static DescriptorSetLayout* Create(JSContext* cx);
        static DescriptorSetLayout* Create(JSContext* cx, Ref<Render::DescriptorSetLayout> dsl);
        static DescriptorSetLayout* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetBindings(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetBindingCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static constexpr JSFunctionSpec Methods[] = { JS_FS_END };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("bindings", JSGetBindings, JSPROP_ENUMERATE),
            JS_PSG("bindingCount", JSGetBindingCount, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = { JS_FS_END };
        static constexpr JSPropertySpec StaticProperties[] = { JS_PS_END };
    };
}
