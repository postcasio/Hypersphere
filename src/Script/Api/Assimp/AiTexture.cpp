#include "AiTexture.h"
#include "../../JSHelper.h"

namespace HS::Script::Api
{
    void AiTexture::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void AiTexture::Trace(JSTracer* trc, JSObject* obj)
    {
        // No JS::Heap fields to trace
    }

    bool AiTexture::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    AiTexture* AiTexture::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* wrap = FromObject(obj);

        if (!InitPrivateData(cx, obj)) return nullptr;
        return wrap;
    }

    AiTexture* AiTexture::Create(JSContext* cx, const char* path, aiTextureMapping mapping, unsigned int uvIndex, float blend, aiTextureOp op, aiTextureMapMode mapMode, int flags)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx)));
        if (!obj) return nullptr;

        auto* inst = FromObject(obj);
        auto* data = inst->GetData();
        data->Path = path ? path : "";
        data->Mapping = mapping;
        data->UVIndex = uvIndex;
        data->Blend = blend;
        data->Op = op;
        data->MapMode = mapMode;
        data->Flags = flags;
        return inst;
    }

    bool AiTexture::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AiTexture cannot be constructed directly");
        return false;
    }

    bool AiTexture::JSGetPath(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();

        JS::RootedString jsstr(cx, JS_NewStringCopyZ(cx, data->Path.c_str()));
        HS_JS_ASSERT(cx, jsstr, "Failed to allocate texture path string");
        args.rval().setString(jsstr);
        return true;
    }

    bool AiTexture::JSGetMapping(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<int32_t>(data->Mapping));
        return true;
    }

    bool AiTexture::JSGetUVIndex(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<int32_t>(data->UVIndex));
        return true;
    }

    bool AiTexture::JSGetBlend(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(static_cast<double>(data->Blend));
        return true;
    }

    bool AiTexture::JSGetOp(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<int32_t>(data->Op));
        return true;
    }

    bool AiTexture::JSGetMapMode(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<int32_t>(data->MapMode));
        return true;
    }

    bool AiTexture::JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiTexture this object");
        const auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<int32_t>(data->Flags));
        return true;
    }

    void AiTexture::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                                   StaticProperties, StaticMethods)};
    }
}

