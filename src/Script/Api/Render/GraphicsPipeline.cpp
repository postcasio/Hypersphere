#include "GraphicsPipeline.h"
#include "PipelineLayout.h"
#include "RenderPass.h"
#include "VertexBufferLayout.h"
#include "Shader.h"
#include "../../JSHelper.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    void GraphicsPipeline::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void GraphicsPipeline::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->PipelineLayoutJs, "GraphicsPipeline::PipelineLayout");
        JS::TraceEdge(trc, &data->RenderPassJs, "GraphicsPipeline::RenderPass");
    }

    GraphicsPipeline* GraphicsPipeline::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    GraphicsPipeline* GraphicsPipeline::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    GraphicsPipeline* GraphicsPipeline::Create(JSContext* cx, Ref<Render::GraphicsPipeline> gp)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(gp);
        return inst;
    }

    bool GraphicsPipeline::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    // Helper: build GraphicsPipelineInfo from JS options. Also returns pl/rp JS refs and collects shader uniques to keep alive until Create.
    static bool ReadGraphicsPipelineInfo(JSContext* cx,
                                         JS::HandleObject options,
                                         Render::GraphicsPipelineInfo& out,
                                         JS::MutableHandleObject outPipelineLayoutJs,
                                         JS::MutableHandleObject outRenderPassJs,
                                         std::vector<Unique<Render::Shader>>& outShaders)
    {
        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);
        out.Name = name;

        // pipelineLayout (required)
        bool hasPl = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "pipelineLayout", hasPl),
                     "GraphicsPipeline.pipelineLayout: query failed");
        HS_JS_ASSERT(cx, hasPl, "GraphicsPipeline.pipelineLayout is required");
        JS::RootedObject plJs(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, options, "pipelineLayout", &plJs),
                     "GraphicsPipeline.pipelineLayout must be an object");
        auto* plWrap = PipelineLayout::FromObject(plJs);
        HS_JS_ASSERT(cx, plWrap && plWrap->GetData() && plWrap->GetData()->Native,
                     "GraphicsPipeline.pipelineLayout: invalid PipelineLayout");
        out.PipelineLayout = plWrap->GetData()->Native;
        outPipelineLayoutJs.set(plJs);

        // renderPass (required)
        bool hasRp = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "renderPass", hasRp),
                     "GraphicsPipeline.renderPass: query failed");
        HS_JS_ASSERT(cx, hasRp, "GraphicsPipeline.renderPass is required");
        JS::RootedObject rpJs(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, options, "renderPass", &rpJs),
                     "GraphicsPipeline.renderPass must be an object");
        auto* rpWrap = RenderPass::FromObject(rpJs);
        HS_JS_ASSERT(cx, rpWrap && rpWrap->GetData() && rpWrap->GetData()->Native,
                     "GraphicsPipeline.renderPass: invalid RenderPass");
        out.RenderPass = rpWrap->GetData()->Native;
        outRenderPassJs.set(rpJs);

        // vertexBufferLayout (optional): support JS VertexBufferLayout object or POJO with elements
        bool hasVbl = false;
        if (JSHelper::HasProperty(cx, options, "vertexBufferLayout", hasVbl) && hasVbl)
        {
            JS::RootedValue vblVal(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyValue(cx, options, "vertexBufferLayout", &vblVal),
                         "vertexBufferLayout get failed");
            HS_JS_ASSERT(cx, vblVal.isObject(), "vertexBufferLayout must be an object");
            JS::RootedObject vblObj(cx, &vblVal.toObject());

            auto* vblWrap = VertexBufferLayout::FromObject(vblObj);
            HS_JS_ASSERT(cx, vblWrap && vblWrap->GetData(), "vertexBufferLayout must be a VertexBufferLayout instance");
            out.VertexBufferLayout = vblWrap->GetData()->Native; // copy by value
        }

        // shaderStages (required)
        bool hasStages = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "shaderStages", hasStages),
                     "GraphicsPipeline.shaderStages: query failed");
        HS_JS_ASSERT(cx, hasStages, "GraphicsPipeline.shaderStages is required");
        JS::RootedObject stagesArr(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "shaderStages", &stagesArr),
                     "GraphicsPipeline.shaderStages must be an array");
        u32 stageCount = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, stagesArr, stageCount), "shaderStages must be an array");
        out.ShaderStages.clear();
        out.ShaderStages.reserve(stageCount);
        outShaders.clear();
        for (u32 i = 0; i < stageCount; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, stagesArr, i, &v), "Failed reading shaderStages[%u]",
                         i);
            HS_JS_ASSERT(cx, v.isObject(), "shaderStages[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());

            // stage (required)
            bool hasStage = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "stage", hasStage), "shaderStages[%u].stage query failed", i);
            HS_JS_ASSERT(cx, hasStage, "shaderStages[%u].stage is required", i);
            u32 stage = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "stage", stage),
                         "shaderStages[%u].stage must be a number", i);

            // module (required Shader object)
            bool hasModule = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "module", hasModule), "shaderStages[%u].module query failed",
                         i);
            HS_JS_ASSERT(cx, hasModule, "shaderStages[%u].module is required", i);
            JS::RootedObject modObj(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, o, "module", &modObj),
                         "shaderStages[%u].module must be an object", i);
            auto* shaderWrap = Shader::FromObject(modObj);
            HS_JS_ASSERT(cx, shaderWrap && shaderWrap->GetData() && shaderWrap->GetData()->Native,
                         "shaderStages[%u].module must be a Shader instance", i);

            // Use the JS-owned Shader; no need to move ownership
            auto* shaderPtr = shaderWrap->GetData()->Native.get();

            out.ShaderStages.push_back(Render::PipelineShaderStageInfo{
                .Stage = static_cast<vk::ShaderStageFlagBits>(stage), .Module = shaderPtr
            });
        }

        // polygonMode (optional)
        u32 polygonMode = static_cast<u32>(vk::PolygonMode::eFill);
        JSHelper::GetPropertyUint32(cx, options, "polygonMode", polygonMode);
        out.PolygonMode = static_cast<vk::PolygonMode>(polygonMode);

        // cullMode (optional)
        u32 cullMode = static_cast<u32>(vk::CullModeFlagBits::eBack);
        JSHelper::GetPropertyUint32(cx, options, "cullMode", cullMode);
        out.CullMode = static_cast<vk::CullModeFlags>(cullMode);

        // depth test/write and compare op
        JSHelper::GetPropertyBool(cx, options, "depthTestEnable", out.DepthTestEnable);
        JSHelper::GetPropertyBool(cx, options, "depthWriteEnable", out.DepthWriteEnable);
        u32 depthCompareOp = static_cast<u32>(vk::CompareOp::eLessOrEqual);
        JSHelper::GetPropertyUint32(cx, options, "depthCompareOp", depthCompareOp);
        out.DepthCompareOp = static_cast<vk::CompareOp>(depthCompareOp);

        // colorBlendAttachments (optional array of attachment states)
        bool hasBlend = false;
        if (JSHelper::HasProperty(cx, options, "colorBlendAttachments", hasBlend) && hasBlend)
        {
            JS::RootedObject arr(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "colorBlendAttachments", &arr),
                         "colorBlendAttachments must be an array");
            u32 len = 0;
            HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arr, len), "colorBlendAttachments must be an array");
            out.ColorBlendAttachments.reserve(len);
            for (u32 i = 0; i < len; ++i)
            {
                JS::RootedValue v(cx);
                HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arr, i, &v),
                             "Failed reading colorBlendAttachments[%u]", i);
                HS_JS_ASSERT(cx, v.isObject(), "colorBlendAttachments[%u] must be an object", i);
                JS::RootedObject o(cx, &v.toObject());
                vk::PipelineColorBlendAttachmentState s{};
                u32 colorWriteMask = static_cast<u32>(vk::ColorComponentFlagBits::eR) |
                    static_cast<u32>(vk::ColorComponentFlagBits::eG) |
                    static_cast<u32>(vk::ColorComponentFlagBits::eB) |
                    static_cast<u32>(vk::ColorComponentFlagBits::eA);
                JSHelper::GetPropertyUint32(cx, o, "colorWriteMask", colorWriteMask);
                s.colorWriteMask = static_cast<vk::ColorComponentFlags>(colorWriteMask);
                bool blendEnable = false;
                JSHelper::GetPropertyBool(cx, o, "blendEnable", blendEnable);
                s.blendEnable = blendEnable;
                u32 srcColorBlendFactor = static_cast<u32>(vk::BlendFactor::eOne);
                JSHelper::GetPropertyUint32(cx, o, "srcColorBlendFactor", srcColorBlendFactor);
                s.srcColorBlendFactor = static_cast<vk::BlendFactor>(srcColorBlendFactor);
                u32 dstColorBlendFactor = static_cast<u32>(vk::BlendFactor::eZero);
                JSHelper::GetPropertyUint32(cx, o, "dstColorBlendFactor", dstColorBlendFactor);
                s.dstColorBlendFactor = static_cast<vk::BlendFactor>(dstColorBlendFactor);
                u32 colorBlendOp = static_cast<u32>(vk::BlendOp::eAdd);
                JSHelper::GetPropertyUint32(cx, o, "colorBlendOp", colorBlendOp);
                s.colorBlendOp = static_cast<vk::BlendOp>(colorBlendOp);
                u32 srcAlphaBlendFactor = static_cast<u32>(vk::BlendFactor::eOne);
                JSHelper::GetPropertyUint32(cx, o, "srcAlphaBlendFactor", srcAlphaBlendFactor);
                s.srcAlphaBlendFactor = static_cast<vk::BlendFactor>(srcAlphaBlendFactor);
                u32 dstAlphaBlendFactor = static_cast<u32>(vk::BlendFactor::eZero);
                JSHelper::GetPropertyUint32(cx, o, "dstAlphaBlendFactor", dstAlphaBlendFactor);
                s.dstAlphaBlendFactor = static_cast<vk::BlendFactor>(dstAlphaBlendFactor);
                u32 alphaBlendOp = static_cast<u32>(vk::BlendOp::eAdd);
                JSHelper::GetPropertyUint32(cx, o, "alphaBlendOp", alphaBlendOp);
                s.alphaBlendOp = static_cast<vk::BlendOp>(alphaBlendOp);
                out.ColorBlendAttachments.emplace_back(s);
            }
        }

        return true;
    }

    bool GraphicsPipeline::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1),
                     "GraphicsPipeline constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "GraphicsPipeline constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &GraphicsPipeline::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid GraphicsPipeline 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        Render::GraphicsPipelineInfo info{};
        JS::RootedObject plJs(cx);
        JS::RootedObject rpJs(cx);
        std::vector<Unique<Render::Shader>> shaders;
        HS_JS_ASSERT(cx, ReadGraphicsPipelineInfo(cx, options, info, &plJs, &rpJs, shaders),
                     "Invalid GraphicsPipeline options");

        auto native = Render::GraphicsPipeline::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create GraphicsPipeline");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);
        self->GetData()->PipelineLayoutJs = plJs.get();
        self->GetData()->RenderPassJs = rpJs.get();

        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool GraphicsPipeline::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid GraphicsPipeline this object");
        const auto name = FromObject(thisObj)->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool GraphicsPipeline::JSGetPipelineLayout(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid GraphicsPipeline this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->PipelineLayoutJs, "GraphicsPipeline has no PipelineLayout reference");
        args.rval().setObject(*self->GetData()->PipelineLayoutJs);
        return true;
    }

    bool GraphicsPipeline::JSGetRenderPass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid GraphicsPipeline this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->RenderPassJs, "GraphicsPipeline has no RenderPass reference");
        args.rval().setObject(*self->GetData()->RenderPassJs);
        return true;
    }

    void GraphicsPipeline::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose a few enums used by pipeline creation
        // PolygonMode
        JS::RootedObject poly(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, poly, "eFill", static_cast<u32>(vk::PolygonMode::eFill));
        JSHelper::SetPropertyUint32(cx, poly, "eLine", static_cast<u32>(vk::PolygonMode::eLine));
        JSHelper::SetPropertyUint32(cx, poly, "ePoint", static_cast<u32>(vk::PolygonMode::ePoint));
        JS::RootedValue polyVal(cx, JS::ObjectValue(*poly));
        JS_SetProperty(cx, global, "PolygonMode", polyVal);

        // CullMode
        JS::RootedObject cull(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, cull, "eNone", static_cast<u32>(vk::CullModeFlagBits::eNone));
        JSHelper::SetPropertyUint32(cx, cull, "eFront", static_cast<u32>(vk::CullModeFlagBits::eFront));
        JSHelper::SetPropertyUint32(cx, cull, "eBack", static_cast<u32>(vk::CullModeFlagBits::eBack));
        JSHelper::SetPropertyUint32(cx, cull, "eFrontAndBack",
                                    static_cast<u32>(vk::CullModeFlagBits::eFrontAndBack));
        JS::RootedValue cullVal(cx, JS::ObjectValue(*cull));
        JS_SetProperty(cx, global, "CullMode", cullVal);

        // CompareOp
        JS::RootedObject cmp(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, cmp, "eNever", static_cast<u32>(vk::CompareOp::eNever));
        JSHelper::SetPropertyUint32(cx, cmp, "eLess", static_cast<u32>(vk::CompareOp::eLess));
        JSHelper::SetPropertyUint32(cx, cmp, "eEqual", static_cast<u32>(vk::CompareOp::eEqual));
        JSHelper::SetPropertyUint32(cx, cmp, "eLessOrEqual", static_cast<u32>(vk::CompareOp::eLessOrEqual));
        JSHelper::SetPropertyUint32(cx, cmp, "eGreater", static_cast<u32>(vk::CompareOp::eGreater));
        JSHelper::SetPropertyUint32(cx, cmp, "eNotEqual", static_cast<u32>(vk::CompareOp::eNotEqual));
        JSHelper::SetPropertyUint32(cx, cmp, "eGreaterOrEqual", static_cast<u32>(vk::CompareOp::eGreaterOrEqual));
        JSHelper::SetPropertyUint32(cx, cmp, "eAlways", static_cast<u32>(vk::CompareOp::eAlways));
        JS::RootedValue cmpVal(cx, JS::ObjectValue(*cmp));
        JS_SetProperty(cx, global, "CompareOp", cmpVal);

        // BlendFactor
        JS::RootedObject bf(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, bf, "eZero", static_cast<u32>(vk::BlendFactor::eZero));
        JSHelper::SetPropertyUint32(cx, bf, "eOne", static_cast<u32>(vk::BlendFactor::eOne));
        JSHelper::SetPropertyUint32(cx, bf, "eSrcAlpha", static_cast<u32>(vk::BlendFactor::eSrcAlpha));
        JSHelper::SetPropertyUint32(cx, bf, "eOneMinusSrcAlpha",
                                    static_cast<u32>(vk::BlendFactor::eOneMinusSrcAlpha));
        JSHelper::SetPropertyUint32(cx, bf, "eDstAlpha", static_cast<u32>(vk::BlendFactor::eDstAlpha));
        JSHelper::SetPropertyUint32(cx, bf, "eOneMinusDstAlpha",
                                    static_cast<u32>(vk::BlendFactor::eOneMinusDstAlpha));
        JS::RootedValue bfVal(cx, JS::ObjectValue(*bf));
        JS_SetProperty(cx, global, "BlendFactor", bfVal);

        // BlendOp
        JS::RootedObject bo(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, bo, "eAdd", static_cast<u32>(vk::BlendOp::eAdd));
        JSHelper::SetPropertyUint32(cx, bo, "eSubtract", static_cast<u32>(vk::BlendOp::eSubtract));
        JSHelper::SetPropertyUint32(cx, bo, "eReverseSubtract", static_cast<u32>(vk::BlendOp::eReverseSubtract));
        JSHelper::SetPropertyUint32(cx, bo, "eMin", static_cast<u32>(vk::BlendOp::eMin));
        JSHelper::SetPropertyUint32(cx, bo, "eMax", static_cast<u32>(vk::BlendOp::eMax));
        JS::RootedValue boVal(cx, JS::ObjectValue(*bo));
        JS_SetProperty(cx, global, "BlendOp", boVal);

        // ShaderStage (bitmask)
        JS::RootedObject stage(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, stage, "eVertex", static_cast<u32>(vk::ShaderStageFlagBits::eVertex));
        JSHelper::SetPropertyUint32(cx, stage, "eTessellationControl",
                                    static_cast<u32>(vk::ShaderStageFlagBits::eTessellationControl));
        JSHelper::SetPropertyUint32(cx, stage, "eTessellationEvaluation",
                                    static_cast<u32>(vk::ShaderStageFlagBits::eTessellationEvaluation));
        JSHelper::SetPropertyUint32(cx, stage, "eGeometry", static_cast<u32>(vk::ShaderStageFlagBits::eGeometry));
        JSHelper::SetPropertyUint32(cx, stage, "eFragment", static_cast<u32>(vk::ShaderStageFlagBits::eFragment));
        JSHelper::SetPropertyUint32(cx, stage, "eCompute", static_cast<u32>(vk::ShaderStageFlagBits::eCompute));
        JSHelper::SetPropertyUint32(cx, stage, "eAllGraphics",
                                    static_cast<u32>(vk::ShaderStageFlagBits::eAllGraphics));
        JSHelper::SetPropertyUint32(cx, stage, "eAll", static_cast<u32>(vk::ShaderStageFlagBits::eAll));
        JS::RootedValue stageVal(cx, JS::ObjectValue(*stage));
        JS_SetProperty(cx, global, "ShaderStage", stageVal);

        // ColorComponent (bitmask)
        JS::RootedObject cc(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, cc, "eR", static_cast<u32>(vk::ColorComponentFlagBits::eR));
        JSHelper::SetPropertyUint32(cx, cc, "eG", static_cast<u32>(vk::ColorComponentFlagBits::eG));
        JSHelper::SetPropertyUint32(cx, cc, "eB", static_cast<u32>(vk::ColorComponentFlagBits::eB));
        JSHelper::SetPropertyUint32(cx, cc, "eA", static_cast<u32>(vk::ColorComponentFlagBits::eA));
        JS::RootedValue ccVal(cx, JS::ObjectValue(*cc));
        JS_SetProperty(cx, global, "ColorComponent", ccVal);
    }
}
