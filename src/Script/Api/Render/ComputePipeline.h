#pragma once

#include "../../JSEngine.h"
#include "../../../Render/ComputePipeline.h"

namespace HS::Script::Api
{
    struct ComputePipeline
    {
        struct Data
        {
            // Keep JS references for re-exposing and ensuring dependencies stay alive.
            JS::Heap<JSObject*> PipelineLayoutJs{nullptr};
            JS::Heap<JSObject*> ShaderJs{nullptr};

            // Native engine ComputePipeline
            Ref<Render::ComputePipeline> Native{};
        };

        enum Slots
        {
            DataSlot,
            SlotCount
        };

        SCRIPT_OBJECT(ComputePipeline)
        SCRIPT_DATA_METHODS(Data)

        static ComputePipeline* Create(JSContext* cx);
        static ComputePipeline* Create(JSContext* cx, Ref<Render::ComputePipeline> cp);
        static ComputePipeline* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetPipelineLayout(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetShader(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("pipelineLayout", JSGetPipelineLayout, JSPROP_ENUMERATE),
            JS_PSG("shader", JSGetShader, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

