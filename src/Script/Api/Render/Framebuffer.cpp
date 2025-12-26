#include "Framebuffer.h"
#include "RenderPass.h"
#include "ImageView.h"
#include "../../JSHelper.h"
#include "../Math/UVec2.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    void Framebuffer::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        delete data; // JS::Heap fields are traced in Trace
    }

    void Framebuffer::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->RenderPassJs, "Framebuffer::RenderPass");
        for (auto& h : data->AttachmentJs)
        {
            JS::TraceEdge(trc, &h, "Framebuffer::Attachment");
        }
    }

    Framebuffer* Framebuffer::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    Framebuffer* Framebuffer::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Framebuffer* Framebuffer::Create(JSContext* cx, Ref<Render::Framebuffer> fb, JS::HandleObject renderPassJs,
                                     const std::vector<JS::Heap<JSObject*>>& attachmentJs)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(fb);
        inst->GetData()->RenderPassJs = renderPassJs.get();
        inst->GetData()->AttachmentJs = attachmentJs;
        return inst;
    }

    bool Framebuffer::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    static bool ReadFramebufferInfo(JSContext* cx, JS::HandleObject obj, Render::FramebufferInfo& out,
                                    JS::MutableHandleObject outRenderPassJs,
                                    std::vector<JS::Heap<JSObject*>>& outAttachmentJs)
    {
        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, obj, "name", name);
        out.Name = name;

        // renderPass (required): a JS RenderPass object
        bool hasRP = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "renderPass", hasRP),
                     "Framebuffer.renderPass: failed to query");
        HS_JS_ASSERT(cx, hasRP, "Framebuffer.renderPass is required");
        JS::RootedObject rpJs(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, obj, "renderPass", &rpJs),
                     "Framebuffer.renderPass must be an object");
        auto* rpWrap = RenderPass::FromObject(rpJs);
        HS_JS_ASSERT(cx, rpWrap && rpWrap->GetData() && rpWrap->GetData()->Native,
                     "Framebuffer.renderPass: invalid RenderPass");
        out.RenderPass = rpWrap->GetData()->Native;
        outRenderPassJs.set(rpJs);

        // attachments (required): array of ImageView objects
        bool hasAtt = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "attachments", hasAtt),
                     "Framebuffer.attachments: failed to query");
        HS_JS_ASSERT(cx, hasAtt, "Framebuffer.attachments is required");
        JS::RootedObject arr(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, obj, "attachments", &arr),
                     "Framebuffer.attachments must be an array");
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arr, len), "attachments must be an array");
        out.Attachments.reserve(len);
        outAttachmentJs.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arr, i, &v), "Failed reading attachments[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "attachments[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());
            auto* ivWrap = ImageView::FromObject(o);
            HS_JS_ASSERT(cx, ivWrap && ivWrap->GetData() && ivWrap->GetData()->Native,
                         "attachments[%u]: invalid ImageView", i);
            out.Attachments.emplace_back(ivWrap->GetData()->Native);
            outAttachmentJs.emplace_back(JS::Heap<JSObject*>{o.get()});
        }

        // width (required)
        bool hasW = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "width", hasW), "Framebuffer.width: failed to query");
        HS_JS_ASSERT(cx, hasW, "Framebuffer.width is required");
        u32 w = 0;
        HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "width", w), "Framebuffer.width must be a number");
        out.Width = w;

        // height (required)
        bool hasH = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "height", hasH), "Framebuffer.height: failed to query");
        HS_JS_ASSERT(cx, hasH, "Framebuffer.height is required");
        u32 h = 0;
        HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "height", h), "Framebuffer.height must be a number");
        out.Height = h;

        // layers (optional)
        u32 layers = 1;
        JSHelper::GetPropertyUint32(cx, obj, "layers", layers);
        out.Layers = layers;

        return true;
    }

    bool Framebuffer::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "Framebuffer constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "Framebuffer constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Framebuffer::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        Render::FramebufferInfo info{};
        JS::RootedObject rpJs(cx);
        std::vector<JS::Heap<JSObject*>> attachmentJs;
        HS_JS_ASSERT(cx, ReadFramebufferInfo(cx, options, info, &rpJs, attachmentJs), "Invalid Framebuffer options");

        auto native = Render::Framebuffer::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create Framebuffer");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);
        self->GetData()->RenderPassJs = rpJs.get();
        self->GetData()->AttachmentJs = std::move(attachmentJs);

        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool Framebuffer::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        const auto name = self->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool Framebuffer::JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        auto extent = self->GetData()->Native->GetExtent();
        auto* vwrap = UVec2::Create(cx, extent);
        HS_JS_ASSERT(cx, vwrap, "Failed to create Vec3 object");
        JS::RootedObject vobj(cx, UVec2::AsObject(vwrap));
        args.rval().setObject(*vobj);
        return true;
    }

    bool Framebuffer::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native->GetExtent().x));
        return true;
    }

    bool Framebuffer::JSGetHeight(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native->GetExtent().y));
        return true;
    }

    bool Framebuffer::JSGetLayers(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native->GetLayers()));
        return true;
    }

    bool Framebuffer::JSGetAttachments(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        const auto& attachments = self->GetData()->AttachmentJs;
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, attachments.size()));
        HS_JS_ASSERT(cx, arr, "Failed to create attachments array");
        for (u32 i = 0; i < attachments.size(); ++i)
        {
            JS::RootedValue v(cx, JS::ObjectValue(*attachments[i]));
            JS_DefineElement(cx, arr, i, v, JSPROP_ENUMERATE);
        }
        args.rval().setObject(*arr);
        return true;
    }

    bool Framebuffer::JSGetRenderPass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Framebuffer this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->RenderPassJs, "Framebuffer has no RenderPass reference");
        args.rval().setObject(*self->GetData()->RenderPassJs);
        return true;
    }

    void Framebuffer::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
