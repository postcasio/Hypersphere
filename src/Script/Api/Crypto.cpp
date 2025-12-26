#include "Crypto.h"

#include "../JSHelper2.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <array>
#include <js/experimental/TypedData.h>

namespace HS::Script::Api
{
    void Crypto::Finalize(JS::GCContext* /*gcx*/, JSObject* /*obj*/)
    {
    }

    void Crypto::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    bool Crypto::InitPrivateData(JSContext* /*cx*/, JSObject* /*obj*/)
    {
        return true;
    }

    Crypto* Crypto::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    Crypto* Crypto::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        return Create(cx, obj);
    }

    bool Crypto::Constructor(JSContext* cx, u32 /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "Crypto cannot be constructed");
        return false;
    }

    static void FillRandomBytes(std::span<uint8_t> out)
    {
        static thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<uint32_t> dist(0, 255);
        for (size_t i = 0; i < out.size(); ++i)
        {
            out[i] = static_cast<uint8_t>(dist(rng));
        }
    }

    bool Crypto::JSFuncGetRandomValues(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        if (args.length() < 1 || !args[0].isObject())
        {
            JS_ReportErrorUTF8(cx, "getRandomValues requires a TypedArray or ArrayBufferView");
            return false;
        }

        JS::RootedObject target(cx, &args[0].toObject());

        if (!JS_IsArrayBufferViewObject(target))
        {
            JS_ReportErrorUTF8(cx, "getRandomValues requires a TypedArray or ArrayBufferView");
            return false;
        }

        std::span<uint8_t> bytes;
        if (!JSHelper2::ReadArrayBufferOrView(cx, target, bytes))
        {
            JS_ReportErrorUTF8(cx, "Failed to access ArrayBufferView data");
            return false;
        }

        FillRandomBytes(bytes);

        args.rval().setObject(*target);
        return true;
    }

    static std::string UUIDv4()
    {
        std::array<uint8_t, 16> b;
        static thread_local std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<uint32_t> dist(0, 255);
        for (size_t i = 0; i < b.size(); ++i) b[i] = static_cast<uint8_t>(dist(rng));

        // Set version (4) and variant (RFC 4122)
        b[6] = static_cast<uint8_t>((b[6] & 0x0F) | 0x40);
        b[8] = static_cast<uint8_t>((b[8] & 0x3F) | 0x80);

        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (size_t i = 0; i < b.size(); ++i)
        {
            oss << std::setw(2) << static_cast<int>(b[i]);
            if (i == 3 || i == 5 || i == 7 || i == 9) oss << '-';
        }
        return oss.str();
    }

    bool Crypto::JSFuncRandomUUID(JSContext* cx, u32 /*argc*/, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(0, vp);
        std::string s = UUIDv4();
        args.rval().setString(JSHelper2::CreateString(cx, s));
        return true;
    }

    void Crypto::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties,
                         StaticMethods)
        };

        JS::RootedObject cryptoObj(cx, AsObject(Create(cx)));
        JS::RootedValue cryptoVal(cx, JS::ObjectValue(*cryptoObj));
        JS_SetProperty(cx, global, "crypto", cryptoVal);
    }
}

