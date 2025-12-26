#include "RenderPass.h"
#include "../../JSHelper.h"
#include "Image.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    // Expect attachments as an array of objects with fields mapping to vk::AttachmentDescription
    // Fields: format (vk::Format, required), samples (vk::SampleCountFlagBits), loadOp, storeOp,
    //         stencilLoadOp, stencilStoreOp, initialLayout (vk::ImageLayout), finalLayout (vk::ImageLayout)
    static bool ReadAttachments(JSContext* cx, JS::HandleObject arrObj, std::vector<vk::AttachmentDescription>& out)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arrObj, len), "attachments must be an array");
        out.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arrObj, i, &v), "Failed reading attachments[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "attachments[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());

            vk::AttachmentDescription desc{};

            // format (required)
            bool hasFormat = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "format", hasFormat), "attachments[%u].format query failed",
                         i);
            HS_JS_ASSERT(cx, hasFormat, "attachments[%u].format is required", i);
            u32 format = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "format", format),
                         "attachments[%u].format must be a number", i);
            desc.format = static_cast<vk::Format>(format);

            // samples (optional)
            u32 samples = static_cast<u32>(vk::SampleCountFlagBits::e1);
            JSHelper::GetPropertyUint32(cx, o, "samples", samples);
            desc.samples = static_cast<vk::SampleCountFlagBits>(samples);

            // load/store ops (optionals)
            u32 loadOp = static_cast<u32>(vk::AttachmentLoadOp::eLoad);
            u32 storeOp = static_cast<u32>(vk::AttachmentStoreOp::eStore);
            JSHelper::GetPropertyUint32(cx, o, "loadOp", loadOp);
            JSHelper::GetPropertyUint32(cx, o, "storeOp", storeOp);
            desc.loadOp = static_cast<vk::AttachmentLoadOp>(loadOp);
            desc.storeOp = static_cast<vk::AttachmentStoreOp>(storeOp);

            u32 sLoadOp = static_cast<u32>(vk::AttachmentLoadOp::eDontCare);
            u32 sStoreOp = static_cast<u32>(vk::AttachmentStoreOp::eDontCare);
            JSHelper::GetPropertyUint32(cx, o, "stencilLoadOp", sLoadOp);
            JSHelper::GetPropertyUint32(cx, o, "stencilStoreOp", sStoreOp);
            desc.stencilLoadOp = static_cast<vk::AttachmentLoadOp>(sLoadOp);
            desc.stencilStoreOp = static_cast<vk::AttachmentStoreOp>(sStoreOp);

            // layouts (optionals)
            u32 initialLayout = static_cast<u32>(vk::ImageLayout::eUndefined);
            u32 finalLayout = static_cast<u32>(vk::ImageLayout::eGeneral);
            JSHelper::GetPropertyUint32(cx, o, "initialLayout", initialLayout);
            JSHelper::GetPropertyUint32(cx, o, "finalLayout", finalLayout);
            desc.initialLayout = static_cast<vk::ImageLayout>(initialLayout);
            desc.finalLayout = static_cast<vk::ImageLayout>(finalLayout);

            out.emplace_back(desc);
        }
        return true;
    }

    void RenderPass::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void RenderPass::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    RenderPass* RenderPass::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    RenderPass* RenderPass::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    RenderPass* RenderPass::Create(JSContext* cx, Ref<Render::RenderPass> rp)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(rp);
        return inst;
    }

    bool RenderPass::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    bool RenderPass::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "RenderPass constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "RenderPass constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &RenderPass::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid RenderPass 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);

        // attachments (required)
        bool hasAttachments = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "attachments", hasAttachments),
                     "RenderPass.attachments: failed to query");
        HS_JS_ASSERT(cx, hasAttachments, "RenderPass.attachments is required");
        JS::RootedObject attachments(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "attachments", &attachments),
                     "RenderPass.attachments must be an array");
        std::vector<vk::AttachmentDescription> nativeAttachments;
        HS_JS_ASSERT(cx, ReadAttachments(cx, attachments, nativeAttachments), "Invalid RenderPass.attachments");

        Render::RenderPassInfo info{};
        info.Name = name;
        info.Attachments = std::move(nativeAttachments);

        auto native = Render::RenderPass::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create RenderPass");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);

        args.rval().setObject(*thisObj);
        return true;
    }

    bool RenderPass::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid RenderPass this object");
        const auto& name = FromObject(thisObj)->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool RenderPass::JSGetAttachments(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid RenderPass this object");
        const auto& attachments = FromObject(thisObj)->GetData()->Native->GetAttachments();

        JS::RootedObject arr(cx, JS::NewArrayObject(cx, attachments.size()));
        HS_JS_ASSERT(cx, arr, "Failed to create attachments array");
        for (u32 i = 0; i < attachments.size(); ++i)
        {
            const auto& a = attachments[i];
            JS::RootedObject o(cx, JS_NewPlainObject(cx));
            JSHelper::SetPropertyUint32(cx, o, "format", static_cast<u32>(a.format));
            JSHelper::SetPropertyUint32(cx, o, "samples", static_cast<u32>(a.samples));
            JSHelper::SetPropertyUint32(cx, o, "loadOp", static_cast<u32>(a.loadOp));
            JSHelper::SetPropertyUint32(cx, o, "storeOp", static_cast<u32>(a.storeOp));
            JSHelper::SetPropertyUint32(cx, o, "stencilLoadOp", static_cast<u32>(a.stencilLoadOp));
            JSHelper::SetPropertyUint32(cx, o, "stencilStoreOp", static_cast<u32>(a.stencilStoreOp));
            JSHelper::SetPropertyUint32(cx, o, "initialLayout", static_cast<u32>(a.initialLayout));
            JSHelper::SetPropertyUint32(cx, o, "finalLayout", static_cast<u32>(a.finalLayout));
            JS::RootedValue ov(cx, JS::ObjectValue(*o));
            JS_DefineElement(cx, arr, i, ov, JSPROP_ENUMERATE);
        }
        args.rval().setObject(*arr);
        return true;
    }

    void RenderPass::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose constants needed by attachments
        // SampleCountFlagBits
        JS::RootedObject samples(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, samples, "e1", static_cast<u32>(vk::SampleCountFlagBits::e1));
        JSHelper::SetPropertyUint32(cx, samples, "e2", static_cast<u32>(vk::SampleCountFlagBits::e2));
        JSHelper::SetPropertyUint32(cx, samples, "e4", static_cast<u32>(vk::SampleCountFlagBits::e4));
        JSHelper::SetPropertyUint32(cx, samples, "e8", static_cast<u32>(vk::SampleCountFlagBits::e8));
        JSHelper::SetPropertyUint32(cx, samples, "e16", static_cast<u32>(vk::SampleCountFlagBits::e16));
        JSHelper::SetPropertyUint32(cx, samples, "e32", static_cast<u32>(vk::SampleCountFlagBits::e32));
        JSHelper::SetPropertyUint32(cx, samples, "e64", static_cast<u32>(vk::SampleCountFlagBits::e64));
        JS::RootedValue samplesVal(cx, JS::ObjectValue(*samples));
        JS_SetProperty(cx, global, "SampleCount", samplesVal);

        // AttachmentLoadOp
        JS::RootedObject loadOp(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, loadOp, "eLoad", static_cast<u32>(vk::AttachmentLoadOp::eLoad));
        JSHelper::SetPropertyUint32(cx, loadOp, "eClear", static_cast<u32>(vk::AttachmentLoadOp::eClear));
        JSHelper::SetPropertyUint32(cx, loadOp, "eDontCare", static_cast<u32>(vk::AttachmentLoadOp::eDontCare));
        JS::RootedValue loadOpVal(cx, JS::ObjectValue(*loadOp));
        JS_SetProperty(cx, global, "AttachmentLoadOp", loadOpVal);

        // AttachmentStoreOp
        JS::RootedObject storeOp(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, storeOp, "eStore", static_cast<u32>(vk::AttachmentStoreOp::eStore));
        JSHelper::SetPropertyUint32(cx, storeOp, "eDontCare", static_cast<u32>(vk::AttachmentStoreOp::eDontCare));
        JS::RootedValue storeOpVal(cx, JS::ObjectValue(*storeOp));
        JS_SetProperty(cx, global, "AttachmentStoreOp", storeOpVal);

        // ImageLayout (subset commonly needed for attachments)
        JS::RootedObject layout(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, layout, "eUndefined", static_cast<u32>(vk::ImageLayout::eUndefined));
        JSHelper::SetPropertyUint32(cx, layout, "eGeneral", static_cast<u32>(vk::ImageLayout::eGeneral));
        JSHelper::SetPropertyUint32(cx, layout, "eColorAttachmentOptimal",
                                    static_cast<u32>(vk::ImageLayout::eColorAttachmentOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eDepthStencilAttachmentOptimal",
                                    static_cast<u32>(vk::ImageLayout::eDepthStencilAttachmentOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eDepthStencilReadOnlyOptimal",
                                    static_cast<u32>(vk::ImageLayout::eDepthStencilReadOnlyOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eShaderReadOnlyOptimal",
                                    static_cast<u32>(vk::ImageLayout::eShaderReadOnlyOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eTransferSrcOptimal",
                                    static_cast<u32>(vk::ImageLayout::eTransferSrcOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eTransferDstOptimal",
                                    static_cast<u32>(vk::ImageLayout::eTransferDstOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eDepthReadOnlyStencilAttachmentOptimal",
                                    static_cast<u32>(vk::ImageLayout::eDepthReadOnlyStencilAttachmentOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "eDepthAttachmentStencilReadOnlyOptimal",
                                    static_cast<u32>(vk::ImageLayout::eDepthAttachmentStencilReadOnlyOptimal));
        JSHelper::SetPropertyUint32(cx, layout, "ePresentSrcKHR",
                                    static_cast<u32>(vk::ImageLayout::ePresentSrcKHR));
        JS::RootedValue layoutVal(cx, JS::ObjectValue(*layout));
        JS_SetProperty(cx, global, "ImageLayout", layoutVal);
    }
}
