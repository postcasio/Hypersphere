#pragma once

#include "../../JSEngine.h"
#include "../../../Render/PipelineLayout.h"

namespace HS::Script::Api
{
    struct PipelineLayout
    {
        struct Data
        {
            // Keep JS references for descriptor set layouts so getters can return stable objects
            std::vector<JS::Heap<JSObject*>> DescriptorSetLayoutsJs{};
            // Native engine PipelineLayout
            Ref<Render::PipelineLayout> Native{};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(PipelineLayout)
        SCRIPT_DATA_METHODS(Data)

        static PipelineLayout* Create(JSContext* cx);
        static PipelineLayout* Create(JSContext* cx, Ref<Render::PipelineLayout> native, const std::vector<JS::Heap<JSObject*>>& dslJs);
        static PipelineLayout* Create(JSContext* cx, Ref<Render::PipelineLayout> pl);
        static PipelineLayout* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetDescriptorSetLayouts(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetPushConstantRanges(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("descriptorSetLayouts", JSGetDescriptorSetLayouts, JSPROP_ENUMERATE),
            JS_PSG("pushConstantRanges", JSGetPushConstantRanges, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
