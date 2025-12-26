#pragma once

#include "../../JSEngine.h"
#include "../../../Render/DescriptorSet.h"

namespace HS::Script::Api
{
    struct DescriptorSet
    {
        struct Data
        {
            Ref<Render::DescriptorSet> Native; // underlying engine descriptor set
            JS::Heap<JSObject*> LayoutJs{nullptr}; // keep JS ref to layout for introspection
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(DescriptorSet)
        SCRIPT_DATA_METHODS(Data)

        static DescriptorSet* Create(JSContext* cx);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static DescriptorSet* Create(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncUpdate(JSContext* cx, u32 argc, JS::Value* vp); // update writes

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetLayout(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("update", JSFuncUpdate, 1, JSPROP_ENUMERATE),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("layout", JSGetLayout, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
