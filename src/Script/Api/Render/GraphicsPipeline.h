#pragma once

#include "../../JSEngine.h"
#include "../../../Render/GraphicsPipeline.h"
#include "../../../Render/VertexBufferLayout.h"

namespace HS::Script::Api
{
    struct GraphicsPipeline
    {
        struct Data
        {
            // Keep JS references for re-exposing
            JS::Heap<JSObject*> PipelineLayoutJs{nullptr};
            JS::Heap<JSObject*> RenderPassJs{nullptr};
            // Native engine GraphicsPipeline
            Ref<Render::GraphicsPipeline> Native{};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(GraphicsPipeline)
        SCRIPT_DATA_METHODS(Data)

        static GraphicsPipeline* Create(JSContext* cx);
        static GraphicsPipeline* Create(JSContext* cx, Ref<Render::GraphicsPipeline> gp);
        static GraphicsPipeline* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetPipelineLayout(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetRenderPass(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("pipelineLayout", JSGetPipelineLayout, JSPROP_ENUMERATE),
            JS_PSG("renderPass", JSGetRenderPass, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
