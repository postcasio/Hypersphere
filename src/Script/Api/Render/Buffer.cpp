#include "Buffer.h"
#include "../../JSHelper.h"
#include <js/ArrayBuffer.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void Buffer::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Buffer::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    Buffer* Buffer::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        auto* inst = Create(cx, obj);
        return inst;
    }

    Buffer* Buffer::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    Buffer* Buffer::Create(JSContext* cx, Ref<Render::Buffer> buffer)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;

        inst->GetData()->Native = std::move(buffer);
        return inst;
    }

    bool Buffer::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    static bool ReadBufferInfo(JSContext* cx, JS::HandleValue value, Render::BufferInfo& out, string& outError)
    {

        if (!value.isObject())
        {
            JS_ReportErrorUTF8(cx, "options must be an object");
            return false;
        }

        JS::RootedObject obj(cx, &value.toObject());
        if (!JSHelper2::ReadPropOptionalString(cx, obj, "name", out.Name))
        {
            outError = "name must be a string";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalUint64(cx, obj, "size", out.Size))
        {
            outError = "size must be a number";
            return false;
        }

        u32 usage;
        if (!JSHelper2::ReadPropUint32(cx, obj, "usage", usage))
        {
            outError = "usage must be a number";
            return false;
        }

        out.Usage = static_cast<vk::BufferUsageFlags>(usage);

        return true;
    }

    bool Buffer::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Buffer::Clasp, args))));

        Render::BufferInfo info{};

        if (argc > 0)
        {
            JS::RootedValue options(cx, args.get(0));

            string parseError;

            if (!ReadBufferInfo(cx, options, info, parseError))
            {
                JS_ReportErrorUTF8(cx, "Buffer: %s", parseError.c_str());
                return false;
            }
        }
        else
        {
            JS_ReportErrorUTF8(cx, "Buffer: options is required");
            return false;
        }

        auto native = Render::Buffer::Create(info);
        FromObject(thisObj)->GetData()->Native = std::move(native);

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Buffer::JSFuncUpload(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Buffer this object");
            return false;
        }

        auto* self = FromObject(thisObj);

        std::span<u8> bytes;
        if (!JSHelper2::ReadArrayBufferOrView(cx, args[0], bytes)) {
            JS_ReportErrorUTF8(cx, "buffer must be an ArrayBuffer or TypedArray");
            return false;
        }

        self->GetData()->Native->Upload(bytes);

        args.rval().setUndefined();
        return true;
    }

    bool Buffer::JSFuncDownload(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Buffer this object");
            return false;
        }

        auto* self = FromObject(thisObj);

        auto span = self->GetData()->Native->Download();

        JS::RootedObject arr(cx, JSHelper2::CreateArrayBuffer(cx, span));

        free(span.data());

        args.rval().set(JS::ObjectValue(*arr));
        return true;
    }

    void Buffer::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        JS::RootedObject usage(cx, JS_NewPlainObject(cx));

        JSHelper2::SetPropertyUint32(cx, usage, "eTransferSrc", static_cast<u32>(vk::BufferUsageFlagBits::eTransferSrc));
        JSHelper2::SetPropertyUint32(cx, usage, "eTransferDst", static_cast<u32>(vk::BufferUsageFlagBits::eTransferDst));
        JSHelper2::SetPropertyUint32(cx, usage, "eUniformTexelBuffer",
                                    static_cast<u32>(vk::BufferUsageFlagBits::eUniformTexelBuffer));
        JSHelper2::SetPropertyUint32(cx, usage, "eStorageTexelBuffer",
                                    static_cast<u32>(vk::BufferUsageFlagBits::eStorageTexelBuffer));
        JSHelper2::SetPropertyUint32(cx, usage, "eUniformBuffer",
                                    static_cast<u32>(vk::BufferUsageFlagBits::eUniformBuffer));
        JSHelper2::SetPropertyUint32(cx, usage, "eStorageBuffer",
                                    static_cast<u32>(vk::BufferUsageFlagBits::eStorageBuffer));
        JSHelper2::SetPropertyUint32(cx, usage, "eIndexBuffer", static_cast<u32>(vk::BufferUsageFlagBits::eIndexBuffer));
        JSHelper2::SetPropertyUint32(cx, usage, "eVertexBuffer",
                                    static_cast<u32>(vk::BufferUsageFlagBits::eVertexBuffer));
        JSHelper2::SetPropertyUint32(cx, usage, "eIndirectBuffer",
                                    static_cast<u32>(vk::BufferUsageFlagBits::eIndirectBuffer));
        JS::RootedValue usageVal(cx, JS::ObjectValue(*usage));
        JSHelper2::SetPropertyValue(cx, global, "BufferUsageFlags", usageVal);
    }
}
