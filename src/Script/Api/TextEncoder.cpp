#include "TextEncoder.h"
#include "../JSHelper2.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    void TextEncoder::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void TextEncoder::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool TextEncoder::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new TextEncoderData{});
        return true;
    }

    TextEncoder* TextEncoder::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    TextEncoder* TextEncoder::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    bool TextEncoder::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &TextEncoder::Clasp, args))));

        // Accept optional encoding string but currently only utf-8 supported
        if (argc > 0)
        {
            std::string enc;
            if (!JSHelper2::ReadArgString(cx, args, 0, enc))
            {
                JS_ReportErrorUTF8(cx, "encoding must be a string");
                return false;
            }
            auto* data = FromObject(thisObj)->GetData();
            data->Encoding = enc;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool TextEncoder::JSFuncEncode(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid TextEncoder this object");
            return false;
        }

        std::string input;
        if (!JSHelper2::ReadArgString(cx, args, 0, input))
        {
            JS_ReportErrorUTF8(cx, "TextEncoder.encode requires a string");
            return false;
        }

        // Create ArrayBuffer from UTF-8 bytes
        std::span<u8> span(reinterpret_cast<u8*>(const_cast<char*>(input.data())), input.size());
        JS::RootedObject ab(cx, JSHelper2::CreateArrayBuffer(cx, span));
        if (!ab)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }

        // Return the ArrayBuffer (caller can create a Uint8Array view if needed)
        args.rval().setObject(*ab);
        return true;
    }

    void TextEncoder::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties, StaticMethods)
        };
    }
}
