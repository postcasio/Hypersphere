#include "RenderContext.h"
#include "../../JSHelper.h"
#include "SwapChain.h"
#include "CommandBuffer.h"
#include "Image.h"
#include "../../../Render/Context.h"
#include "../../../Application.h"
#include "../Math/Vec2.h"

namespace HS::Script::Api
{
    void RenderContext::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void RenderContext::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();

        JS::TraceEdge(trc, &data->SwapChain, "RenderContext::SwapChain");
    }

    RenderContext* RenderContext::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));

        if (!obj)
        {
            return nullptr;
        }

        auto* inst = Create(cx, obj);
        return inst;
    }

    RenderContext* RenderContext::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool RenderContext::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{JS::Heap<JSObject*>{nullptr}};
        FromObject(obj)->SetData(data);
        return true;
    }

    bool RenderContext::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "RenderContext cannot be constructed");
        return false;
    }

    bool RenderContext::JSGetSwapChain(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!data->SwapChain)
        {
            data->SwapChain = SwapChain::AsObject(SwapChain::Create(cx));
        }

        args.rval().setObject(*data->SwapChain);

        return true;
    }

    bool RenderContext::JSFuncGetCurrentCommandBuffer(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        // Get current frame's native command buffer as a shared Ref
        auto& frame = Render::Context::Instance().GetCurrentFrame();
        Ref<Render::CommandBuffer> native = frame.GetCommandBuffer();

        // Wrap and return as JS CommandBuffer
        auto* jsCb = CommandBuffer::Create(cx, native);
        if (!jsCb)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }
        args.rval().setObject(*CommandBuffer::AsObject(jsCb));
        return true;
    }

    bool RenderContext::JSFuncGetImGuiImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        // Get the engine ImGui image
        Ref<Render::Image> native = Render::Context::Instance().GetImGuiImage();

        if (!native)
        {
            args.rval().setNull();
            return true;
        }

        // Wrap and return as JS Image
        auto* jsImg = Image::Create(cx, std::move(native));
        if (!jsImg)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }

        args.rval().setObject(*Image::AsObject(jsImg));
        return true;
    }

    bool RenderContext::JSFuncRenderImGui(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        // Expect one argument: a CommandBuffer object
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "renderImGui expects (commandBuffer)");
        HS_JS_ASSERT(cx, args[0].isObject(), "renderImGui expects (commandBuffer)");

        auto* cbWrap = CommandBuffer::FromObject(&args[0].toObject());
        HS_JS_ASSERT(cx, cbWrap && cbWrap->GetData() && cbWrap->GetData()->Native, "Invalid CommandBuffer");

        // Call the native RenderImGui
        Render::Context::Instance().RenderImGui(*cbWrap->GetData()->Native);

        args.rval().setUndefined();
        return true;
    }

    bool RenderContext::JSFuncSubmitImmediateCommands(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        // Expect one argument: a CommandBuffer object
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "submitImmediateCommands expects (commandBuffer)");
        HS_JS_ASSERT(cx, args[0].isObject(), "submitImmediateCommands expects (commandBuffer)");

        auto* cbWrap = CommandBuffer::FromObject(&args[0].toObject());
        HS_JS_ASSERT(cx, cbWrap && cbWrap->GetData() && cbWrap->GetData()->Native, "Invalid CommandBuffer");

        // Call the native SubmitImmediateCommands
        Render::Context::Instance().SubmitImmediateCommands(*cbWrap->GetData()->Native);

        args.rval().setUndefined();
        return true;
    }

    bool RenderContext::JSGetDisplayScale(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        auto scale = ImGui::GetIO().DisplayFramebufferScale;

        auto vec = Vec2::Create(cx, {scale.x, scale.y});

        args.rval().setObject(*Vec2::AsObject(vec));
        return true;
    }

    void RenderContext::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
