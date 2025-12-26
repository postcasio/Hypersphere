#include "TextDecoder.h"
#include "../JSHelper2.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    void TextDecoder::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void TextDecoder::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool TextDecoder::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new TextDecoderData{});
        return true;
    }

    TextDecoder* TextDecoder::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    TextDecoder* TextDecoder::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    bool TextDecoder::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &TextDecoder::Clasp, args))));

        // Optional options parameter: encoding or options object
        if (argc > 0)
        {
            // If first arg is string, set encoding; otherwise if object read properties
            if (args[0].isString())
            {
                std::string enc;
                if (!JSHelper2::ReadArgString(cx, args, 0, enc))
                {
                    JS_ReportErrorUTF8(cx, "encoding must be a string");
                    return false;
                }
                FromObject(thisObj)->GetData()->Encoding = enc;
            }
            else if (args[0].isObject())
            {
                JS::RootedObject opts(cx, &args[0].toObject());
                // Read 'fatal' and 'ignoreBOM' props if present
                JS::RootedValue v(cx);
                if (JS_GetProperty(cx, opts, "fatal", &v) && v.isBoolean())
                {
                    FromObject(thisObj)->GetData()->Fatal = v.toBoolean();
                }
                if (JS_GetProperty(cx, opts, "ignoreBOM", &v) && v.isBoolean())
                {
                    FromObject(thisObj)->GetData()->IgnoreBOM = v.toBoolean();
                }
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool TextDecoder::JSFuncDecode(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid TextDecoder this object");
            return false;
        }

        if (argc < 1)
        {
            JS_ReportErrorUTF8(cx, "TextDecoder.decode requires a buffer argument");
            return false;
        }

        std::span<u8> bytes;
        if (!JSHelper2::ReadArrayBufferOrView(cx, args[0], bytes))
        {
            JS_ReportErrorUTF8(cx, "TextDecoder.decode requires an ArrayBuffer or ArrayBufferView");
            return false;
        }

        // Create JS string from UTF-8 bytes
        JS::RootedString s(cx, JSHelper2::CreateString(cx, std::string_view(reinterpret_cast<const char*>(bytes.data()), bytes.size())));
        if (!s)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }

        args.rval().setString(s);
        return true;
    }

    void TextDecoder::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties, StaticMethods)
        };
    }
}
