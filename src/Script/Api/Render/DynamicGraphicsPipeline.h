#pragma once

#include "../../JSEngine.h"
#include "../../../Render/DynamicGraphicsPipeline.h"
#include "../../../Render/VertexBufferLayout.h"

namespace HS::Script::Api
{
    struct DynamicGraphicsPipeline
    {
        struct Data
        {
            // Keep JS references for re-exposing
            JS::Heap<JSObject*> PipelineLayoutJs{nullptr};
            // Native engine DynamicGraphicsPipeline
            Ref<Render::DynamicGraphicsPipeline> Native{};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(DynamicGraphicsPipeline)
        SCRIPT_DATA_METHODS(Data)

        static DynamicGraphicsPipeline* Create(JSContext* cx);
        static DynamicGraphicsPipeline* Create(JSContext* cx,
                                               Ref<Render::DynamicGraphicsPipeline> native,
                                               JS::HandleObject pipelineLayoutJs);
        static DynamicGraphicsPipeline* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetPipelineLayout(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("pipelineLayout", JSGetPipelineLayout, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
