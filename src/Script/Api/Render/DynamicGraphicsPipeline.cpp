#include "DynamicGraphicsPipeline.h"
#include "PipelineLayout.h"
#include "VertexBufferLayout.h"
#include "Shader.h"
#include "../../JSHelper.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    void DynamicGraphicsPipeline::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void DynamicGraphicsPipeline::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->PipelineLayoutJs, "DynamicGraphicsPipeline::PipelineLayout");
    }

    DynamicGraphicsPipeline* DynamicGraphicsPipeline::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    DynamicGraphicsPipeline* DynamicGraphicsPipeline::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    DynamicGraphicsPipeline* DynamicGraphicsPipeline::Create(JSContext* cx,
                                                             Ref<Render::DynamicGraphicsPipeline> native,
                                                             JS::HandleObject pipelineLayoutJs)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(native);
        inst->GetData()->PipelineLayoutJs = pipelineLayoutJs.get();
        return inst;
    }

    bool DynamicGraphicsPipeline::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    static bool ReadColorAttachments(JSContext* cx, JS::HandleObject arr,
                                     std::vector<Render::PipelineAttachmentInfo>& out)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arr, len), "colorAttachments must be an array");
        out.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arr, i, &v), "Failed reading colorAttachments[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "colorAttachments[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());

            u32 format = static_cast<u32>(vk::Format::eUndefined);
            JSHelper::GetPropertyUint32(cx, o, "format", format);

            // Optional blend attachment state object
            vk::PipelineColorBlendAttachmentState blend{};
            bool hasBlend = false;
            if (JSHelper::HasProperty(cx, o, "blend", hasBlend) && hasBlend)
            {
                JS::RootedObject bo(cx);
                HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, o, "blend", &bo),
                             "colorAttachments[%u].blend must be an object", i);
                u32 colorWriteMask = static_cast<u32>(vk::ColorComponentFlagBits::eR) |
                    static_cast<u32>(vk::ColorComponentFlagBits::eG) |
                    static_cast<u32>(vk::ColorComponentFlagBits::eB) |
                    static_cast<u32>(vk::ColorComponentFlagBits::eA);
                JSHelper::GetPropertyUint32(cx, bo, "colorWriteMask", colorWriteMask);
                blend.colorWriteMask = static_cast<vk::ColorComponentFlags>(colorWriteMask);
                bool blendEnable = false;
                JSHelper::GetPropertyBool(cx, bo, "blendEnable", blendEnable);
                blend.blendEnable = blendEnable;
                u32 srcColorBlendFactor = static_cast<u32>(vk::BlendFactor::eOne);
                JSHelper::GetPropertyUint32(cx, bo, "srcColorBlendFactor", srcColorBlendFactor);
                blend.srcColorBlendFactor = static_cast<vk::BlendFactor>(srcColorBlendFactor);
                u32 dstColorBlendFactor = static_cast<u32>(vk::BlendFactor::eZero);
                JSHelper::GetPropertyUint32(cx, bo, "dstColorBlendFactor", dstColorBlendFactor);
                blend.dstColorBlendFactor = static_cast<vk::BlendFactor>(dstColorBlendFactor);
                u32 colorBlendOp = static_cast<u32>(vk::BlendOp::eAdd);
                JSHelper::GetPropertyUint32(cx, bo, "colorBlendOp", colorBlendOp);
                blend.colorBlendOp = static_cast<vk::BlendOp>(colorBlendOp);
                u32 srcAlphaBlendFactor = static_cast<u32>(vk::BlendFactor::eOne);
                JSHelper::GetPropertyUint32(cx, bo, "srcAlphaBlendFactor", srcAlphaBlendFactor);
                blend.srcAlphaBlendFactor = static_cast<vk::BlendFactor>(srcAlphaBlendFactor);
                u32 dstAlphaBlendFactor = static_cast<u32>(vk::BlendFactor::eZero);
                JSHelper::GetPropertyUint32(cx, bo, "dstAlphaBlendFactor", dstAlphaBlendFactor);
                blend.dstAlphaBlendFactor = static_cast<vk::BlendFactor>(dstAlphaBlendFactor);
                u32 alphaBlendOp = static_cast<u32>(vk::BlendOp::eAdd);
                JSHelper::GetPropertyUint32(cx, bo, "alphaBlendOp", alphaBlendOp);
                blend.alphaBlendOp = static_cast<vk::BlendOp>(alphaBlendOp);
            }

            Render::PipelineAttachmentInfo info{};
            info.Format = static_cast<vk::Format>(format);
            info.BlendMode = blend;
            out.emplace_back(info);
        }
        return true;
    }

    static bool ReadShaderStages(JSContext* cx, JS::HandleObject arr,
                                 std::vector<Render::PipelineShaderStageInfo>& out)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arr, len), "shaderStages must be an array");
        out.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arr, i, &v), "Failed reading shaderStages[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "shaderStages[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());

            bool hasStage = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "stage", hasStage), "shaderStages[%u].stage query failed", i);
            HS_JS_ASSERT(cx, hasStage, "shaderStages[%u].stage is required", i);
            u32 stage = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "stage", stage),
                         "shaderStages[%u].stage must be a number", i);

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

            auto* shaderPtr = shaderWrap->GetData()->Native.get();
            out.emplace_back(Render::PipelineShaderStageInfo{
                .Stage = static_cast<vk::ShaderStageFlagBits>(stage), .Module = shaderPtr
            });
        }
        return true;
    }

    bool DynamicGraphicsPipeline::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1),
                     "DynamicGraphicsPipeline constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "DynamicGraphicsPipeline constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &DynamicGraphicsPipeline::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid DynamicGraphicsPipeline 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        Render::DynamicPipelineInfo info{};

        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);
        info.Name = name;

        // pipelineLayout (required)
        bool hasPl = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "pipelineLayout", hasPl),
                     "DynamicGraphicsPipeline.pipelineLayout: query failed");
        HS_JS_ASSERT(cx, hasPl, "DynamicGraphicsPipeline.pipelineLayout is required");
        JS::RootedObject plJs(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, options, "pipelineLayout", &plJs),
                     "DynamicGraphicsPipeline.pipelineLayout must be an object");
        auto* plWrap = PipelineLayout::FromObject(plJs);
        HS_JS_ASSERT(cx, plWrap && plWrap->GetData() && plWrap->GetData()->Native,
                     "DynamicGraphicsPipeline.pipelineLayout: invalid PipelineLayout");
        info.PipelineLayout = plWrap->GetData()->Native;

        // vertexBufferLayout (optional)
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
            info.VertexBufferLayout = vblWrap->GetData()->Native;
        }

        // shaderStages (required)
        bool hasStages = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "shaderStages", hasStages),
                     "DynamicGraphicsPipeline.shaderStages: query failed");
        HS_JS_ASSERT(cx, hasStages, "DynamicGraphicsPipeline.shaderStages is required");
        JS::RootedObject stagesArr(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "shaderStages", &stagesArr),
                     "DynamicGraphicsPipeline.shaderStages must be an array");
        HS_JS_ASSERT(cx, ReadShaderStages(cx, stagesArr, info.ShaderStages),
                     "Invalid DynamicGraphicsPipeline.shaderStages");

        // colorAttachments (optional)
        bool hasColors = false;
        if (JSHelper::HasProperty(cx, options, "colorAttachments", hasColors) && hasColors)
        {
            JS::RootedObject ca(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "colorAttachments", &ca),
                         "colorAttachments must be an array");
            HS_JS_ASSERT(cx, ReadColorAttachments(cx, ca, info.ColorAttachments), "Invalid colorAttachments");
        }

        // depthAttachmentFormat (optional)
        u32 depthFmt = static_cast<u32>(vk::Format::eUndefined);
        JSHelper::GetPropertyUint32(cx, options, "depthAttachmentFormat", depthFmt);
        info.DepthAttachmentFormat = static_cast<vk::Format>(depthFmt);
        // stencilAttachmentFormat (optional)
        u32 stencilFmt = static_cast<u32>(vk::Format::eUndefined);
        JSHelper::GetPropertyUint32(cx, options, "stencilAttachmentFormat", stencilFmt);
        info.StencilAttachmentFormat = static_cast<vk::Format>(stencilFmt);

        // raster state
        u32 polygonMode = static_cast<u32>(vk::PolygonMode::eFill);
        JSHelper::GetPropertyUint32(cx, options, "polygonMode", polygonMode);
        info.PolygonMode = static_cast<vk::PolygonMode>(polygonMode);
        u32 cullMode = static_cast<u32>(vk::CullModeFlagBits::eNone);
        JSHelper::GetPropertyUint32(cx, options, "cullMode", cullMode);
        info.CullMode = static_cast<vk::CullModeFlags>(cullMode);

        // depth state
        JSHelper::GetPropertyBool(cx, options, "depthTestEnable", info.DepthTestEnable);
        JSHelper::GetPropertyBool(cx, options, "depthWriteEnable", info.DepthWriteEnable);
        u32 depthCompareOp = static_cast<u32>(vk::CompareOp::eLessOrEqual);
        JSHelper::GetPropertyUint32(cx, options, "depthCompareOp", depthCompareOp);
        info.DepthCompareOp = static_cast<vk::CompareOp>(depthCompareOp);

        auto native = Render::DynamicGraphicsPipeline::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create DynamicGraphicsPipeline");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);
        self->GetData()->PipelineLayoutJs = plJs.get();

        args.rval().setObject(*thisObj);
        return true;
    }

    bool DynamicGraphicsPipeline::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid DynamicGraphicsPipeline this object");
        const auto name = FromObject(thisObj)->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool DynamicGraphicsPipeline::JSGetPipelineLayout(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid DynamicGraphicsPipeline this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->PipelineLayoutJs, "DynamicGraphicsPipeline has no PipelineLayout reference");
        args.rval().setObject(*self->GetData()->PipelineLayoutJs);
        return true;
    }

    void DynamicGraphicsPipeline::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Reuse enums already exposed by other classes (PolygonMode, CullMode, CompareOp, BlendFactor, BlendOp, ColorComponent, ShaderStage)
        // Nothing additional to define here.
    }
}
