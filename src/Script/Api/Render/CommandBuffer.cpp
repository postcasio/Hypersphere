#include "CommandBuffer.h"
#include "Framebuffer.h"
#include "RenderPass.h"
#include "Buffer.h"
#include "GraphicsPipeline.h"
#include "DynamicGraphicsPipeline.h"
#include "ComputePipeline.h"
#include "Image.h"
#include "ImageView.h"
#include "DescriptorSet.h"
#include "PipelineLayout.h"
#include <js/Array.h>

#include <utility>
#include "../../../Render/Context.h"
#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void CommandBuffer::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void CommandBuffer::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    CommandBuffer* CommandBuffer::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto))));

        return Create(cx, obj);
    }

    CommandBuffer* CommandBuffer::Create(JSContext* cx, Ref<Render::CommandBuffer> native)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto))));

        auto* inst = FromObject(obj);
        auto* data = inst->GetData();

        data->Native = std::move(native);

        return inst;
    }

    CommandBuffer* CommandBuffer::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool CommandBuffer::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &CommandBuffer::Clasp, args))));

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        u32 lvl = static_cast<u32>(vk::CommandBufferLevel::ePrimary);

        JSHelper2::ReadArgOptionalUint32(cx, args, 0, lvl);

        data->Native = Render::CommandBuffer::Create(static_cast<vk::CommandBufferLevel>(lvl));

        args.rval().setObject(*thisObj);
        return true;
    }

    bool CommandBuffer::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    bool CommandBuffer::JSFuncBegin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        u32 flags = 0;
        JSHelper2::ReadArgOptionalUint32(cx, args, 0, flags);
        data->Native->Begin(static_cast<vk::CommandBufferUsageFlags>(flags));

        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncEnd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Native->End();
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBeginRenderPass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject rp(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, RenderPass::Proto, &rp))
        {
            JS_ReportErrorUTF8(cx, "renderPass must be a RenderPass object");
            return false;
        }
        auto* rpData = RenderPass::FromObject(rp)->GetData();
        JS::RootedObject fb(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 1, Framebuffer::Proto, &fb))
        {
            JS_ReportErrorUTF8(cx, "framebuffer must be a Framebuffer object");
            return false;
        }
        auto* fbData = Framebuffer::FromObject(fb)->GetData();

        data->Native->BeginRenderPass(rpData->Native, fbData->Native);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncEndRenderPass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Native->EndRenderPass();
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBindPipeline(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject gp(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, GraphicsPipeline::Proto, &gp))
        {
            JS_ReportErrorUTF8(cx, "pipeline must be a GraphicsPipeline object");
            return false;
        }

        auto* gpData = GraphicsPipeline::FromObject(gp)->GetData();

        data->Native->BindPipeline(gpData->Native);

        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBindDynamicPipeline(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject dpObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, DynamicGraphicsPipeline::Proto, &dpObj))
        {
            JS_ReportErrorUTF8(cx, "pipeline must be a DynamicGraphicsPipeline object");
            return false;
        }

        auto* dpData = DynamicGraphicsPipeline::FromObject(dpObj)->GetData();
        data->Native->BindPipeline(dpData->Native);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBindComputePipeline(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject cp(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, ComputePipeline::Proto, &cp))
        {
            JS_ReportErrorUTF8(cx, "pipeline must be a ComputePipeline object");
            return false;
        }

        auto* cpData = ComputePipeline::FromObject(cp)->GetData();
        data->Native->BindPipeline(cpData->Native);

        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncSetViewport(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        ivec2 off{};
        uvec2 ext{};
        if (!JSHelper2::ReadArgIVec2(cx, args, 0, off))
        {
            JS_ReportErrorUTF8(cx, "offset must be an IVec2 instance");
            return false;
        }
        if (!JSHelper2::ReadArgUVec2(cx, args, 1, ext))
        {
            JS_ReportErrorUTF8(cx, "extent must be a UVec2 instance");
            return false;
        }
        data->Native->SetViewport(off, ext);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncSetScissor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        ivec2 off{};
        uvec2 ext{};
        if (!JSHelper2::ReadArgIVec2(cx, args, 0, off))
        {
            JS_ReportErrorUTF8(cx, "offset must be an IVec2 instance");
            return false;
        }
        if (!JSHelper2::ReadArgUVec2(cx, args, 1, ext))
        {
            JS_ReportErrorUTF8(cx, "extent must be a UVec2 instance");
            return false;
        }
        data->Native->SetScissor(off, ext);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBindVertexBuffer(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject bufObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, Buffer::Proto, &bufObj))
        {
            JS_ReportErrorUTF8(cx, "buffer must be a Buffer object");
            return false;
        }

        auto* bwData = Buffer::FromObject(bufObj)->GetData();
        data->Native->BindVertexBuffer(bwData->Native);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBindIndexBuffer(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject bufObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, Buffer::Proto, &bufObj))
        {
            JS_ReportErrorUTF8(cx, "buffer must be a Buffer object");
            return false;
        }

        auto* bwData = Buffer::FromObject(bufObj)->GetData();
        data->Native->BindIndexBuffer(bwData->Native);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncDraw(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        u32 vertexCount = 0, instanceCount = 1, firstVertex = 0, firstInstance = 0;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, vertexCount))
        {
            JS_ReportErrorUTF8(cx, "vertexCount must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalUint32(cx, args, 1, instanceCount))
        {
            JS_ReportErrorUTF8(cx, "instanceCount must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalUint32(cx, args, 2, firstVertex))
        {
            JS_ReportErrorUTF8(cx, "firstVertex must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalUint32(cx, args, 3, firstInstance))
        {
            JS_ReportErrorUTF8(cx, "firstInstance must be a number");
            return false;
        }
        data->Native->Draw(vertexCount, instanceCount, firstVertex, firstInstance);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncDrawIndexed(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        u32 indexCount = 0, instanceCount = 1, firstIndex = 0, firstInstance = 0;
        i32 vertexOffset = 0;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, indexCount))
        {
            JS_ReportErrorUTF8(cx, "indexCount must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalUint32(cx, args, 1, instanceCount))
        {
            JS_ReportErrorUTF8(cx, "instanceCount must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalUint32(cx, args, 2, firstIndex))
        {
            JS_ReportErrorUTF8(cx, "firstIndex must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalInt32(cx, args, 3, vertexOffset))
        {
            JS_ReportErrorUTF8(cx, "vertexOffset must be a number");
            return false;
        }
        if (!JSHelper2::ReadArgOptionalUint32(cx, args, 4, firstInstance))
        {
            JS_ReportErrorUTF8(cx, "firstInstance must be a number");
            return false;
        }
        data->Native->DrawIndexed(indexCount, instanceCount, firstIndex, vertexOffset, firstInstance);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncDrawFullscreenTriangle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Native->DrawFullscreenTriangle();
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncCopyBufferToImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject bufObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, Buffer::Proto, &bufObj))
        {
            JS_ReportErrorUTF8(cx, "buffer must be a Buffer object");
            return false;
        }
        auto* bwData = Buffer::FromObject(bufObj)->GetData();

        JS::RootedObject imgObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 1, Image::Proto, &imgObj))
        {
            JS_ReportErrorUTF8(cx, "image must be an Image object");
            return false;
        }
        auto* iwData = Image::FromObject(imgObj)->GetData();

        data->Native->CopyBufferToImage(*bwData->Native, *iwData->Native);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncCopyImageToBuffer(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject imgObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, Image::Proto, &imgObj))
        {
            JS_ReportErrorUTF8(cx, "image must be an Image object");
            return false;
        }
        auto* iwData = Image::FromObject(imgObj)->GetData();

        JS::RootedObject bufObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 1, Buffer::Proto, &bufObj))
        {
            JS_ReportErrorUTF8(cx, "buffer must be a Buffer object");
            return false;
        }
        auto* bwData = Buffer::FromObject(bufObj)->GetData();

        data->Native->CopyImageToBuffer(*iwData->Native, *bwData->Native);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBlitImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid CommandBuffer this object");
            return false;
        }

        if (argc < 1 || !args[0].isObject())
        {
            JS_ReportErrorUTF8(cx, "options argument is required and must be an object");
            return false;
        }

        JS::RootedObject options(cx, &args[0].toObject());

        JS::RootedObject srcImgObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, options, "sourceImage", Image::Proto, &srcImgObj))
        {
            JS_ReportErrorUTF8(cx, "sourceImage is required and must be an Image object");
            return false;
        }
        auto* srcData = Image::FromObject(srcImgObj)->GetData();

        JS::RootedObject dstImgObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, options, "destinationImage", Image::Proto, &dstImgObj))
        {
            JS_ReportErrorUTF8(cx, "destinationImage is required and must be an Image object");
            return false;
        }
        auto* dstData = Image::FromObject(dstImgObj)->GetData();

        u32 srcMip = 0;
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "sourceMipLevel", srcMip))
        {
            JS_ReportErrorUTF8(cx, "sourceMipLevel must be a number");
            return false;
        }

        u32 dstMip = 0;
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "destinationMipLevel", dstMip))
        {
            JS_ReportErrorUTF8(cx, "destinationMipLevel must be a number");
            return false;
        }

        ivec3 srcOffset{0,0,0};
        if (!JSHelper2::ReadPropOptionalIVec3(cx, options, "sourceOffset", srcOffset))
        {
            JS_ReportErrorUTF8(cx, "sourceOffset must be an IVec3 instance");
            return false;
        }

        ivec3 dstOffset{0,0,0};
        if (!JSHelper2::ReadPropOptionalIVec3(cx, options, "destinationOffset", dstOffset))
        {
            JS_ReportErrorUTF8(cx, "destinationOffset must be an IVec3 instance");
            return false;
        }

        ivec3 srcExtent{};
        if (!JSHelper2::ReadPropIVec3(cx, options, "sourceExtent", srcExtent))
        {
            JS_ReportErrorUTF8(cx, "sourceExtent is required and must be an IVec3 instance");
            return false;
        }

        ivec3 dstExtent{};
        if (!JSHelper2::ReadPropIVec3(cx, options, "destinationExtent", dstExtent))
        {
            JS_ReportErrorUTF8(cx, "destinationExtent is required and must be an IVec3 instance");
            return false;
        }

        Render::BlitImageInfo info{
            .SourceImage = *srcData->Native,
            .DestinationImage = *dstData->Native,
            .SourceMipLevel = srcMip,
            .DestinationMipLevel = dstMip,
            .SourceOffset = srcOffset,
            .DestinationOffset = dstOffset,
            .SourceExtent = srcExtent,
            .DestinationExtent = dstExtent
        };

        auto* data = FromObject(thisObj)->GetData();
        data->Native->BlitImage(info);

        args.rval().setUndefined();
        return true;
    }

    static bool ReadRenderingAttachment(JSContext* cx, JS::HandleObject obj, Render::RenderingAttachmentInfo& out,
                                        string& outError)
    {
        JS::RootedObject viewObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, obj, "imageView", ImageView::Proto, &viewObj))
        {
            outError = "imageView is required and must be an ImageView instance";
            return false;
        }

        auto* viewData = ImageView::FromObject(viewObj)->GetData();
        out.ImageView = viewData->Native;

        u32 loadOp = static_cast<u32>(vk::AttachmentLoadOp::eLoad);
        if (!JSHelper2::ReadPropOptionalUint32(cx, obj, "loadOp", loadOp))
        {
            outError = "loadOp must be a valid AttachmentLoadOp";
            return false;
        }
        out.LoadOp = static_cast<vk::AttachmentLoadOp>(loadOp);

        u32 storeOp = static_cast<u32>(vk::AttachmentStoreOp::eStore);
        if (!JSHelper2::ReadPropOptionalUint32(cx, obj, "storeOp", storeOp))
        {
            outError = "storeOp must be a valid AttachmentStoreOp";
            return false;
        }
        out.StoreOp = static_cast<vk::AttachmentStoreOp>(storeOp);

        vec4 clearColor{};
        if (!JSHelper2::ReadPropOptionalVec4(cx, obj, "clearColor", clearColor))
        {
            outError = "clearColor must be a Vec4 instance";
            return false;
        }

        out.ClearValue = vk::ClearValue{
            vk::ClearColorValue{std::array<f32, 4>{clearColor.r, clearColor.g, clearColor.b, clearColor.a}}
        };


        bool hasClearDepth = false;
        if (!JS_HasProperty(cx, obj, "clearDepth", &hasClearDepth))
        {
            outError = "clearDepth lookup failed";
            return false;
        }

        if (hasClearDepth)
        {
            f32 d = 1.0;
            if (!JSHelper2::ReadPropFloat(cx, obj, "clearDepth", d))
            {
                JS_ReportErrorUTF8(cx, "clearDepth must be number");
                return false;
            }

            out.ClearValue.depthStencil.depth = d;
        }

        bool hasClearStencil = false;
        if (!JS_HasProperty(cx, obj, "clearStencil", &hasClearStencil))
        {
            outError = "clearStencil lookup failed";
            return false;
        }

        if (hasClearStencil)
        {
            u32 s = 0.0;
            if (!JSHelper2::ReadPropUint32(cx, obj, "clearStencil", s))
            {
                JS_ReportErrorUTF8(cx, "clearStencil must be number");
                return false;
            }

            out.ClearValue.depthStencil.stencil = s;
        }

        return true;
    }

    bool CommandBuffer::JSFuncBeginRendering(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        Render::RenderingInfo info{};

        info.Offset = {0, 0};
        info.LayerCount = 1;
        info.ViewMask = 0;

        if (argc < 1 || !args[0].isObject())
        {
            JS_ReportErrorUTF8(cx, "options argument is required and must be an object");
            return false;
        }

        JS::RootedObject options(cx, &args[0].toObject());

        u32 flags = 0;
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "flags", flags))
        {
            JS_ReportErrorUTF8(cx, "flags must be a valid RenderingFlags");
            return false;
        }
        info.Flags = static_cast<vk::RenderingFlags>(flags);

        if (!JSHelper2::ReadPropOptionalIVec2(cx, options, "offset", info.Offset))
        {
            JS_ReportErrorUTF8(cx, "offset must be an IVec2 instance");
            return false;
        }

        if (!JSHelper2::ReadPropUVec2(cx, options, "extent", info.Extent))
        {
            JS_ReportErrorUTF8(cx, "extent is required and must be a UVec2 instance");
            return false;
        }

        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "layerCount", info.LayerCount))
        {
            JS_ReportErrorUTF8(cx, "layerCount must be a number");
            return false;
        }

        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "viewMask", info.ViewMask))
        {
            JS_ReportErrorUTF8(cx, "viewMask must be a number");
            return false;
        }

        JS::RootedObject arr(cx);
        if (!JSHelper2::ReadPropArray(cx, options, "colorAttachments", &arr))
        {
            JS_ReportErrorUTF8(cx, "colorAttachments must be an array");
            return false;
        }

        u32 len = 0;
        JS::GetArrayLength(cx, arr, &len);

        for (u32 i = 0; i < len; i++)
        {
            JS::RootedObject att(cx);
            if (!JSHelper2::ReadArrayElementObject(cx, arr, i, &att))
            {
                JS_ReportErrorUTF8(cx, "colorAttachments[%u] must be a RenderingAttachmentInit object", i);
                return false;
            }

            Render::RenderingAttachmentInfo attInfo{};

            string parseError;
            if (!ReadRenderingAttachment(cx, att, attInfo, parseError))
            {
                JS_ReportErrorUTF8(cx, "colorAttachments[%u]: %s", i, parseError.c_str());
                return false;
            }

            info.ColorAttachments.push_back(std::move(attInfo));
        }


        JS::RootedObject depth(cx);
        if (!JSHelper2::ReadPropOptionalObject(cx, options, "depthAttachment", &depth))
        {
            JS_ReportErrorUTF8(cx, "depthAttachment must be a RenderingAttachmentInit object");
            return false;
        }

        if (depth)
        {
            Render::RenderingAttachmentInfo attInfo{};
            string parseError;
            if (!ReadRenderingAttachment(cx, depth, attInfo, parseError))
            {
                JS_ReportErrorUTF8(cx, "depthAttachment: %s", parseError.c_str());
                return false;
            }

            info.DepthAttachment = attInfo;
        }

        JS::RootedObject stencil(cx);
        if (!JSHelper2::ReadPropOptionalObject(cx, options, "stencilAttachment", &stencil))
        {
            JS_ReportErrorUTF8(cx, "stencilAttachment must be a RenderingAttachmentInit object");
            return false;
        }
        if (stencil)
        {
            Render::RenderingAttachmentInfo attInfo{};
            string parseError;

            if (!ReadRenderingAttachment(cx, stencil, attInfo, parseError))
            {
                JS_ReportErrorUTF8(cx, "stencilAttachment: %s", parseError.c_str());
                return false;
            }

            info.StencilAttachment = attInfo;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Native->BeginRendering(info);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncEndRendering(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        data->Native->EndRendering();
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncBindDescriptorSets(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        JS::RootedObject options(cx);
        if (!JSHelper2::ReadArgObject(cx, args, 0, &options))
        {
            JS_ReportErrorUTF8(cx, "options is required and must be an object");
            return false;
        }

        JS::RootedObject setsArr(cx);
        if (!JSHelper2::ReadPropArray(cx, options, "descriptorSets", &setsArr))
        {
            JS_ReportErrorUTF8(cx, "descriptorSets is required and must be an array");
            return false;
        }

        u32 len = 0;
        JS::GetArrayLength(cx, setsArr, &len);

        Render::DescriptorSetBindInfo bindInfo{};
        bindInfo.FirstSet = 0;
        bindInfo.PipelineBindPoint = vk::PipelineBindPoint::eGraphics;

        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "firstSet", bindInfo.FirstSet))
        {
            JS_ReportErrorUTF8(cx, "firstSet must be a number");
            return false;
        }

        u32 bp = static_cast<u32>(vk::PipelineBindPoint::eGraphics);
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "bindPoint", bp))
        {
            JS_ReportErrorUTF8(cx, "bindPoint must be a number");
            return false;
        }
        bindInfo.PipelineBindPoint = static_cast<vk::PipelineBindPoint>(bp);

        bindInfo.Sets.reserve(len);

        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedObject set(cx);
            if (!JSHelper2::ReadArrayElementWrapperObject(cx, setsArr, i, DescriptorSet::Proto, &set))
            {
                JS_ReportErrorUTF8(cx, "descriptorSets[%u]: must be an DescriptorSet instance", i);
                return false;
            }

            auto* dsData = DescriptorSet::FromObject(set)->GetData();
            bindInfo.Sets.push_back(dsData->Native);
        }

        auto* data = FromObject(thisObj)->GetData();

        data->Native->BindDescriptorSets(bindInfo);

        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncPushConstants(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        JS::RootedObject options(cx);

        if (!JSHelper2::ReadArgObject(cx, args, 0, &options))
        {
            JS_ReportErrorUTF8(cx, "options is required and must be an object");
            return false;
        }

        JS::RootedObject plObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, options, "pipelineLayout", PipelineLayout::Proto, &plObj))
        {
            JS_ReportErrorUTF8(cx, "pipelineLayout is required and must be a PipelineLayout instance");
            return false;
        }
        auto* plData = PipelineLayout::FromObject(plObj)->GetData();

        u32 stagesNum = 0;
        if (!JSHelper2::ReadPropUint32(cx, options, "stages", stagesNum))
        {
            JS_ReportErrorUTF8(cx, "stages is required and must be a number");
            return false;
        }

        vk::ShaderStageFlags stageFlags = static_cast<vk::ShaderStageFlags>(stagesNum);

        u32 offset = 0;
        JSHelper2::ReadPropOptionalUint32(cx, options, "offset", offset);

        std::span<u8> bytes{};

        if (!JSHelper2::ReadPropArrayBufferOrView(cx, options, "data", bytes))
        {
            JS_ReportErrorUTF8(cx, "data is required and must be an ArrayBuffer or TypedArray");
            return false;
        }

        u32 size = static_cast<u32>(bytes.size());

        // size (optional)
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "size", size))
        {
            JS_ReportErrorUTF8(cx, "size must be a number");
            return false;
        }
        if (size > bytes.size())
        {
            JS_ReportErrorUTF8(cx, "size (%u) exceeds data length (%u)", size, static_cast<u32>(bytes.size()));
            return false;
        }

        // Validate range against pipeline layout push constant ranges (debug aid)
        const auto& ranges = plData->Native->GetPushConstantRanges();
        bool covered = false;
        for (const auto& r : ranges)
        {
            if (offset >= r.Offset && (offset + size) <= (r.Offset + r.Size) && (stageFlags & r.Stages) == stageFlags)
            {
                covered = true;
                break;
            }
        }
        if (!covered)
        {
            JS_ReportErrorUTF8(
                cx, "(offset,size,stages) not covered by any PipelineLayout push constant range");
            return false;
        }

        // Prepare info and dispatch
        Render::PushConstantsInfo info{
            .PipelineLayout = *plData->Native,
            .StageFlags = stageFlags,
            .Offset = offset,
            .Size = size,
            .Data = bytes.data()
        };

        auto* data = FromObject(thisObj)->GetData();
        data->Native->PushConstants(info);
        args.rval().setUndefined();
        return true;
    }

    bool CommandBuffer::JSFuncPipelineBarrier(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());


        JS::RootedObject options(cx);

        if (!JSHelper2::ReadArgObject(cx, args, 0, &options))
        {
            JS_ReportErrorUTF8(cx, "options is required and must be an object");
            return false;
        }

        JS::RootedObject imageObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, options, "image", Image::Proto, &imageObj))
        {
            JS_ReportErrorUTF8(cx, "image must be an Image instance");
            return false;
        }

        auto* imgData = Image::FromObject(imageObj)->GetData();

        // newLayout (required)
        u32 newLayoutNum = 0;
        if (!JSHelper2::ReadPropUint32(cx, options, "newLayout", newLayoutNum))
        {
            JS_ReportErrorUTF8(cx, "newLayout is required and must be a valid ImageLayout value");
            return false;
        }

        Render::ImageBarrier barrier{
            .Image = *imgData->Native,
            .NewLayout = static_cast<vk::ImageLayout>(newLayoutNum)
        };

        // optional fields
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "baseLayer", barrier.BaseLayer))
        {
            JS_ReportErrorUTF8(cx, "baseLayer must be a number");
            return false;
        }
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "layerCount", barrier.LayerCount))
        {
            JS_ReportErrorUTF8(cx, "layerCount must be a number");
            return false;
        }
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "baseMipLevel", barrier.BaseMipLevel))
        {
            JS_ReportErrorUTF8(cx, "baseMipLevel must be a number");
            return false;
        }
        if (!JSHelper2::ReadPropOptionalUint32(cx, options, "mipLevelCount", barrier.MipLevelCount))
        {
            JS_ReportErrorUTF8(cx, "mipLevelCount must be a number");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Native->PipelineBarrier(barrier);
        args.rval().setUndefined();
        return true;
    }

    void CommandBuffer::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose CommandBufferUsageFlags subset
        JS::RootedObject usage(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, usage, "eOneTimeSubmit",
                                    static_cast<u32>(vk::CommandBufferUsageFlagBits::eOneTimeSubmit));
        JSHelper2::SetPropertyUint32(cx, usage, "eRenderPassContinue",
                                    static_cast<u32>(vk::CommandBufferUsageFlagBits::eRenderPassContinue));
        JSHelper2::SetPropertyUint32(cx, usage, "eSimultaneousUse",
                                    static_cast<u32>(vk::CommandBufferUsageFlagBits::eSimultaneousUse));

        JS::RootedValue usageVal(cx, JS::ObjectValue(*usage));
        JSHelper2::SetPropertyValue(cx, global, "CommandBufferUsageFlags", usageVal);

        // Expose PipelineBindPoint constants
        JS::RootedObject bindPoint(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, bindPoint, "eGraphics",
                                    static_cast<u32>(vk::PipelineBindPoint::eGraphics));
        JSHelper2::SetPropertyUint32(cx, bindPoint, "eCompute", static_cast<u32>(vk::PipelineBindPoint::eCompute));

        JS::RootedValue bpVal(cx, JS::ObjectValue(*bindPoint));
        JSHelper2::SetPropertyValue(cx, global, "PipelineBindPoint", bpVal);

        // Expose CommandBufferLevel enum (vk::CommandBufferLevel)
        JS::RootedObject cbLevel(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, cbLevel, "ePrimary",
                                    static_cast<u32>(vk::CommandBufferLevel::ePrimary));
        JSHelper2::SetPropertyUint32(cx, cbLevel, "eSecondary",
                                    static_cast<u32>(vk::CommandBufferLevel::eSecondary));
        JS::RootedValue cbLevelVal(cx, JS::ObjectValue(*cbLevel));
        JSHelper2::SetPropertyValue(cx, global, "CommandBufferLevel", cbLevelVal);
    }
}
