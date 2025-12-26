#include "DescriptorSet.h"
#include "DescriptorSetLayout.h"
#include "ImageView.h"
#include "Sampler.h"
#include "Buffer.h"
#include "../../JSHelper.h"
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void DescriptorSet::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void DescriptorSet::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->LayoutJs, "DescriptorSet::Layout");
    }

    DescriptorSet* DescriptorSet::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    DescriptorSet* DescriptorSet::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool DescriptorSet::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    static bool ReadDescriptorSetInfo(JSContext* cx, JS::HandleObject obj, Render::DescriptorSetInfo& out,
                                      JS::MutableHandleObject layoutJsOut, string& outError)
    {
        if (!JSHelper2::ReadPropOptionalString(cx, obj, "name", out.Name))
        {
            outError = "name must be a string";
            return false;
        }

        JS::RootedObject layoutObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, obj, "layout", DescriptorSetLayout::Proto, &layoutObj))
        {
            outError = "layout must be a DescriptorSetLayout instance";
            return false;
        }

        auto* layoutData = DescriptorSetLayout::FromObject(layoutObj)->GetData();

        out.Layout = layoutData->Native;
        layoutJsOut.set(layoutObj);
        return true;
    }

    bool DescriptorSet::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &DescriptorSet::Clasp, args))));

        JS::RootedObject options(cx);
        if (!JSHelper2::ReadArgObject(cx, args, 0, &options))
        {
            JS_ReportErrorUTF8(cx, "options is required must be an object");
            return false;
        }

        Render::DescriptorSetInfo info{};
        JS::RootedObject layoutJs(cx);
        string parseError;
        if (!ReadDescriptorSetInfo(cx, options, info, &layoutJs, parseError))
        {
            JS_ReportErrorUTF8(cx, "options: %s", parseError.c_str());
            return false;
        }

        auto native = Render::DescriptorSet::Create(info);
        auto* data = FromObject(thisObj)->GetData();

        data->Native = std::move(native);
        data->LayoutJs = layoutJs;

        args.rval().setObject(*thisObj);
        return true;
    }

    static bool ReadWrites(JSContext* cx, JS::HandleObject arrObj, Render::DescriptorSetUpdateInfo& out, string& outError)
    {
        u32 len = 0;
        JSHelper::GetArrayLength(cx, arrObj, len);
        out.Writes.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedObject w(cx);
            if (!JSHelper2::ReadArrayElementObject(cx, arrObj, i, &w))
            {
                outError = fmt::format("writes[{}] must be a DescriptorSetWrite object", i);
                return false;
            }

            Render::DescriptorSetWriteInfo wi{};

            u32 type = 0;
            if (!JSHelper2::ReadPropUint32(cx, w, "type", type))
            {
                outError = fmt::format("writes[{}]: type is required must be a number", i);
                return false;
            }
            wi.Type = static_cast<vk::DescriptorType>(type);

            if (!JSHelper2::ReadPropUint32(cx, w, "binding", wi.Binding))
            {
                outError = fmt::format("writes[{}]: binding is required and must be a number", i);
                return false;
            }

            if (!JSHelper2::ReadPropOptionalUint32(cx, w, "arrayElement", wi.ArrayElement))
            {
                outError = fmt::format("writes[{}]: arrayElement must be a number", i);
                return false;
            }

            JS::RootedObject dataArr(cx);

            if (!JSHelper2::ReadPropArray(cx, w, "data", &dataArr))
            {
                outError = fmt::format("writes[{}]: data is required and must be an array", i);
                return false;
            }

            u32 dlen = 0;
            JS::GetArrayLength(cx, dataArr, &dlen);

            if (wi.Type == vk::DescriptorType::eCombinedImageSampler)
            {
                std::vector<Render::DescriptorImageInfo> imgs;
                imgs.reserve(dlen);
                for (u32 j = 0; j < dlen; ++j)
                {
                    JS::RootedObject dataObj(cx);

                    if (!JSHelper2::ReadArrayElementObject(cx, dataArr, j, &dataObj))
                    {
                        outError = fmt::format("writes[{}].data[{}] must be an object", i, j);
                        return false;
                    }

                    JS::RootedObject imageViewObject(cx);
                    if (!JSHelper2::ReadPropWrapperObject(cx, dataObj, "imageView", ImageView::Proto, &imageViewObject))
                    {
                        outError = fmt::format("writes[{}].data[{}].imageView must be an ImageView instance", i, j);
                        return false;
                    }

                    JS::RootedObject samplerObject(cx);
                    if (!JSHelper2::ReadPropWrapperObject(cx, dataObj, "sampler", Sampler::Proto, &samplerObject))
                    {
                        outError = fmt::format("writes[{}].data[{}].sampler must be a Sampler instance", i, j);
                        return false;
                    }

                    u32 layout = static_cast<u32>(vk::ImageLayout::eShaderReadOnlyOptimal);
                    if (!JSHelper2::ReadPropOptionalUint32(cx, samplerObject, "layout", layout))
                    {
                        outError = fmt::format("writes[{}].data[{}].imageLayout must be a valid ImageLayout value", i, j);
                        return false;
                    }

                    Render::DescriptorImageInfo info{
                        .ImageView = ImageView::FromObject(imageViewObject)->GetData()->Native,
                        .Sampler = Sampler::FromObject(samplerObject)->GetData()->Native,
                        .ImageLayout = static_cast<vk::ImageLayout>(layout)
                    };

                    imgs.emplace_back(std::move(info));
                }

                wi.Data = std::move(imgs);
            }
            else if (wi.Type == vk::DescriptorType::eUniformBuffer || wi.Type == vk::DescriptorType::eStorageBuffer)
            {
                std::vector<Render::DescriptorBufferInfo> bufs;
                bufs.reserve(dlen);
                for (u32 j = 0; j < dlen; ++j)
                {
                    JS::RootedObject dataObj(cx);
                    if (!JSHelper2::ReadArrayElementObject(cx, dataArr, j, &dataObj))
                    {
                        outError = fmt::format("writes[{}].data[{}] must be an object", i, j);
                        return false;
                    }

                    JS::RootedObject bufferObject(cx);
                    if (!JSHelper2::ReadPropWrapperObject(cx, dataObj, "buffer", Buffer::Proto, &bufferObject))
                    {
                        outError = fmt::format("writes[{}].data[{}].buffer must be a Buffer instance", i, j);
                        return false;
                    }

                    u64 offset = 0;
                    if (!JSHelper2::ReadPropOptionalUint64(cx, dataObj, "offset", offset))
                    {
                        outError = fmt::format("writes[{}].data[{}].offset must be a number", i, j);
                        return false;
                    }

                    u64 range = VK_WHOLE_SIZE;
                    if (!JSHelper2::ReadPropOptionalUint64(cx, dataObj, "range", range))
                    {
                        outError = fmt::format("writes[{}].data[{}].range must be a number", i, j);
                        return false;
                    }

                    Render::DescriptorBufferInfo bi{
                        .Buffer = Buffer::FromObject(bufferObject)->GetData()->Native,
                        .Offset = offset,
                        .Range = range
                    };

                    bufs.emplace_back(std::move(bi));
                }
                wi.Data = std::move(bufs);
            }
            else
            {
                outError = fmt::format("writes[{}]: unsupported descriptor type {}", i, static_cast<u32>(wi.Type));
                return false;
            }
            out.Writes.emplace_back(std::move(wi));
        }
        return true;
    }

    bool DescriptorSet::JSFuncUpdate(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid DescriptorSet object");
            return false;
        }

        JS::RootedObject writesArr(cx);
        if (!JSHelper2::ReadArgArray(cx, args, 0, &writesArr))
        {
            JS_ReportErrorUTF8(cx, "writes is required and must be an array");
            return false;
        }

        Render::DescriptorSetUpdateInfo upd{};
        string parseError;
        if (!ReadWrites(cx, writesArr, upd, parseError))
        {
            JS_ReportErrorUTF8(cx, "writes: %s", parseError.c_str());
        }

        FromObject(thisObj)->GetData()->Native->UpdateDescriptorSet(upd);
        args.rval().setUndefined();
        return true;
    }

    bool DescriptorSet::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Native->GetName()));
        return true;
    }

    bool DescriptorSet::JSGetLayout(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setObject(*data->LayoutJs);
        return true;
    }

    void DescriptorSet::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose DescriptorType enum subset used by update
        JS::RootedObject dt(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, dt, "eCombinedImageSampler",
                                    static_cast<u32>(vk::DescriptorType::eCombinedImageSampler));
        JSHelper2::SetPropertyUint32(cx, dt, "eUniformBuffer",
                                    static_cast<u32>(vk::DescriptorType::eUniformBuffer));
        JSHelper2::SetPropertyUint32(cx, dt, "eStorageBuffer",
                                    static_cast<u32>(vk::DescriptorType::eStorageBuffer));
        JS::RootedValue dtVal(cx, JS::ObjectValue(*dt));
        JSHelper2::SetPropertyValue(cx, global, "DescriptorType", dtVal);
    }
}
