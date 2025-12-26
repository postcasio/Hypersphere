#include "ComputePipeline.h"

#include "PipelineLayout.h"
#include "Shader.h"
#include "../../JSHelper.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void ComputePipeline::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void ComputePipeline::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->PipelineLayoutJs, "ComputePipeline::PipelineLayout");
        JS::TraceEdge(trc, &data->ShaderJs, "ComputePipeline::Shader");
    }

    ComputePipeline* ComputePipeline::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        return Create(cx, obj);
    }

    ComputePipeline* ComputePipeline::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    ComputePipeline* ComputePipeline::Create(JSContext* cx, Ref<Render::ComputePipeline> cp)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(cp);
        return inst;
    }

    bool ComputePipeline::InitPrivateData(JSContext* /*cx*/, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    static bool ReadComputePipelineInfo(JSContext* cx,
                                       JS::HandleObject options,
                                       Render::ComputePipelineInfo& out,
                                       JS::MutableHandleObject outPipelineLayoutJs,
                                       JS::MutableHandleObject outShaderJs)
    {
        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);
        out.Name = name;

        // pipelineLayout (required)
        bool hasPl = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "pipelineLayout", hasPl),
                     "ComputePipeline.pipelineLayout: query failed");
        HS_JS_ASSERT(cx, hasPl, "ComputePipeline.pipelineLayout is required");
        JS::RootedObject plJs(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, options, "pipelineLayout", &plJs),
                     "ComputePipeline.pipelineLayout must be an object");
        auto* plWrap = PipelineLayout::FromObject(plJs);
        HS_JS_ASSERT(cx, plWrap && plWrap->GetData() && plWrap->GetData()->Native,
                     "ComputePipeline.pipelineLayout: invalid PipelineLayout");
        out.PipelineLayout = plWrap->GetData()->Native;
        outPipelineLayoutJs.set(plJs);

        // shaderStage (required)
        bool hasStage = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "shaderStage", hasStage),
                     "ComputePipeline.shaderStage: query failed");
        HS_JS_ASSERT(cx, hasStage, "ComputePipeline.shaderStage is required");

        JS::RootedObject stageObj(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, options, "shaderStage", &stageObj),
                     "ComputePipeline.shaderStage must be an object");

        // stage (optional; defaults to compute)
        u32 stage = static_cast<u32>(vk::ShaderStageFlagBits::eCompute);
        JSHelper::GetPropertyUint32(cx, stageObj, "stage", stage);
        HS_JS_ASSERT(cx, stage == static_cast<u32>(vk::ShaderStageFlagBits::eCompute),
                     "ComputePipeline.shaderStage.stage must be ShaderStage.eCompute");

        // module (required Shader object)
        bool hasModule = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, stageObj, "module", hasModule),
                     "ComputePipeline.shaderStage.module: query failed");
        HS_JS_ASSERT(cx, hasModule, "ComputePipeline.shaderStage.module is required");

        JS::RootedObject modObj(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, stageObj, "module", &modObj),
                     "ComputePipeline.shaderStage.module must be an object");
        auto* shaderWrap = Shader::FromObject(modObj);
        HS_JS_ASSERT(cx, shaderWrap && shaderWrap->GetData() && shaderWrap->GetData()->Native,
                     "ComputePipeline.shaderStage.module must be a Shader instance");

        auto* shaderPtr = shaderWrap->GetData()->Native.get();

        out.ShaderStage.Stage = vk::ShaderStageFlagBits::eCompute;
        out.ShaderStage.Module = shaderPtr;

        outShaderJs.set(modObj);

        // Specialization constants are not exposed via JS yet.
        out.SpecializationInfo = nullptr;

        return true;
    }

    bool ComputePipeline::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1),
                     "ComputePipeline constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "ComputePipeline constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &ComputePipeline::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid ComputePipeline 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        Render::ComputePipelineInfo info{};
        JS::RootedObject plJs(cx);
        JS::RootedObject shaderJs(cx);
        HS_JS_ASSERT(cx, ReadComputePipelineInfo(cx, options, info, &plJs, &shaderJs),
                     "Invalid ComputePipeline options");

        auto native = Render::ComputePipeline::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create ComputePipeline");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);
        self->GetData()->PipelineLayoutJs = plJs.get();
        self->GetData()->ShaderJs = shaderJs.get();

        args.rval().setObject(*thisObj);
        return true;
    }

    bool ComputePipeline::JSGetName(JSContext* cx, u32 /*argc*/, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(0, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid ComputePipeline this object");
        auto* self = FromObject(thisObj);
        const auto name = self->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool ComputePipeline::JSGetPipelineLayout(JSContext* cx, u32 /*argc*/, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(0, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid ComputePipeline this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->PipelineLayoutJs, "ComputePipeline has no PipelineLayout reference");
        args.rval().setObject(*self->GetData()->PipelineLayoutJs);
        return true;
    }

    bool ComputePipeline::JSGetShader(JSContext* cx, u32 /*argc*/, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(0, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid ComputePipeline this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->ShaderJs, "ComputePipeline has no Shader reference");
        args.rval().setObject(*self->GetData()->ShaderJs);
        return true;
    }

    void ComputePipeline::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}

