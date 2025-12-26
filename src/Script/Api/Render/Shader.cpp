#include "Shader.h"
#include "../../JSHelper.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void Shader::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Shader::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    Shader* Shader::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    Shader* Shader::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!Shader::InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Shader* Shader::Create(JSContext* cx, Unique<Render::Shader> native)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(native);
        return inst;
    }

    bool Shader::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    bool Shader::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "Shader constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "Shader constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Shader::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid Shader 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);
        std::string entryPoint = "main";
        JSHelper::GetPropertyString(cx, options, "entryPoint", entryPoint);

        bool hasPath = false;
        bool hasBinary = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "path", hasPath), "Shader.path query failed");
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "binary", hasBinary), "Shader.binary query failed");
        Unique<Render::Shader> sh;
        if (hasPath)
        {
            std::string pathStr;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyString(cx, options, "path", pathStr), "Shader.path must be a string");
            sh = Render::Shader::Create(Render::ShaderInfo{
                .Name = name, .Path = pathStr, .EntryPoint = entryPoint
            });
        }
        else
        {
            JS::RootedValue binVal(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyValue(cx, options, "binary", &binVal), "Shader.binary get failed");
            std::span<u8> bytes;
            HS_JS_ASSERT(cx, JSHelper::GetArrayBufferOrViewSpan(cx, binVal, bytes),
                         "Shader.binary must be an ArrayBuffer, SharedArrayBuffer, or TypedArray");
            sh = Render::Shader::Create(Render::ShaderBinaryInfo{
                .Name = name, .Binary = bytes, .EntryPoint = entryPoint
            });
        }

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(sh);

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Shader::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Shader this object");
        auto* self = FromObject(thisObj);
        const auto& n = self->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, n.c_str(), n.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool Shader::JSGetEntryPoint(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Shader this object");
        auto* self = FromObject(thisObj);
        const auto& ep = self->GetData()->Native->GetEntryPoint();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, ep.c_str(), ep.size()));
        args.rval().setString(jsstr);
        return true;
    }

    void Shader::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
