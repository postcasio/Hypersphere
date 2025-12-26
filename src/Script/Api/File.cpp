#include "File.h"

#include "../JSHelper2.h"

namespace HS::Script::Api
{
    void File::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!inst) return;
        auto* data = inst->GetData();
        if (data && data->Handle)
        {
            fclose(data->Handle);
            data->Handle = nullptr;
        }
    }

    void File::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    bool File::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        inst->SetData(new Data());
        return true;
    }

    File* File::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    File* File::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    File* File::Create(JSContext* cx, FILE* handle)
    {
        auto* inst = Create(cx);
        inst->GetData()->Handle = handle;
        return inst;
    }

    bool File::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "File cannot be constructed");
        return false;
    }

    bool File::JSFuncRead(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();
        if (!data->Handle)
        {
            JS_ReportErrorUTF8(cx, "file is closed");
            return false;
        }

        size_t count = 1024;
        if (argc >= 1)
        {
            u32 val;
            if (!JSHelper2::ReadArgUint32(cx, args, 0, val))
            {
                JS_ReportErrorUTF8(cx, "size must be a number");
                return false;
            }
            count = val;
        }

        std::vector<u8> buf(count);
        size_t n = fread(buf.data(), 1, count, data->Handle);

        JS::RootedObject ab(cx, JSHelper2::CreateArrayBuffer(cx, std::span<u8>(buf.data(), n)));
        if (!ab)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }
        JS::RootedValue v(cx, JS::ObjectValue(*ab));
        args.rval().set(v);
        return true;
    }

    bool File::JSFuncReadAll(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();
        if (!data || !data->Handle)
        {
            JS_ReportErrorUTF8(cx, "file is closed");
            return false;
        }

        std::vector<u8> out;
        const size_t chunk = 4096;
        std::vector<u8> tmp(chunk);
        while (!feof(data->Handle))
        {
            size_t r = fread(tmp.data(), 1, chunk, data->Handle);
            if (r == 0) break;
            out.insert(out.end(), tmp.begin(), tmp.begin() + r);
        }

        JS::RootedObject ab(cx, JSHelper2::CreateArrayBuffer(cx, std::span<u8>(out.data(), out.size())));
        if (!ab)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }
        JS::RootedValue v(cx, JS::ObjectValue(*ab));
        args.rval().set(v);
        return true;
    }

    bool File::JSFuncWrite(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();
        if (!data || !data->Handle)
        {
            JS_ReportErrorUTF8(cx, "file is closed");
            return false;
        }

        std::span<u8> bytes;
        if (!JSHelper2::ReadArrayBufferOrView(cx, args[0], bytes))
        {
            JS_ReportErrorUTF8(cx, "data must be ArrayBuffer or TypedArray");
            return false;
        }

        size_t written = fwrite(bytes.data(), 1, bytes.size(), data->Handle);
        args.rval().setInt32((i32)written);
        return true;
    }

    bool File::JSFuncClose(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();
        if (data && data->Handle)
        {
            fclose(data->Handle);
            data->Handle = nullptr;
        }
        args.rval().setUndefined();
        return true;
    }

    bool File::JSFuncEof(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();
        if (!data || !data->Handle)
        {
            JS_ReportErrorUTF8(cx, "file is closed");
            return false;
        }

        args.rval().setBoolean(feof(data->Handle) != 0);
        return true;
    }

    void File::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = { cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties, StaticMethods) };
    }
}
