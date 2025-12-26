#include "Console.h"

#include "../JSHelper2.h"
#include "../../Log.h"

namespace HS::Script::Api
{
    void Console::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
    }

    void Console::Trace(JSTracer* trc, JSObject* obj)
    {
    }

    bool Console::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        return true;
    }

    Console* Console::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Console* Console::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));

        if (!obj)
        {
            return nullptr;
        }

        return Create(cx, obj);
    }

    bool Console::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "Console cannot be constructed" );
        return false;
    }

    bool Console::JSFuncLog(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(1, vp);

        string message;
        if (!JSHelper2::ReadArgString(cx, args,0, message))
        {
            JS_ReportErrorUTF8(cx, "console.log: message must be a string");
            return false;
        }

        Log::Info("[JS] {}", message.c_str());

        args.rval().setUndefined();
        return true;
    }

    bool Console::JSFuncInfo(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(1, vp);

        string message;
        if (!JSHelper2::ReadArgString(cx, args, 0, message))
        {
            JS_ReportErrorUTF8(cx, "console.info: message must be a string");
            return false;
        }

        Log::Info("[JS] {}", message.c_str());

        args.rval().setUndefined();
        return true;
    }

    bool Console::JSFuncWarn(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(1, vp);

        string message;
        if (!JSHelper2::ReadArgString(cx, args, 0, message))
        {
            JS_ReportErrorUTF8(cx, "console.warn: message must be a string");
            return false;
        }

        Log::Warn("[JS] {}", message.c_str());

        args.rval().setUndefined();
        return true;
    }

    bool Console::JSFuncError(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(1, vp);

        string message;
        if (!JSHelper2::ReadArgString(cx, args, 0, message))
        {
            JS_ReportErrorUTF8(cx, "console.error: message must be a string");
            return false;
        }

        Log::Error("[JS] {}", message.c_str());

        args.rval().setUndefined();
        return true;
    }

    void Console::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties, StaticMethods)};

        JS::RootedValue objVal(cx, JS::ObjectValue(*AsObject(Create(cx))));
        JS_SetProperty(cx, global, "console", objVal);
    }
}
