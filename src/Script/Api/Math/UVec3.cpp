#include "UVec3.h"
#include "UVec2.h"
#include "UVec4.h"
#include "VecUtils.h"
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api {

    void UVec3::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UVec3::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool UVec3::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    UVec3* UVec3::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    UVec3* UVec3::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    UVec3* UVec3::Create(JSContext* cx, uvec3 value)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        auto* wrapper = Create(cx, obj);
        wrapper->GetData()->Value = value;
        return wrapper;
    }

    bool UVec3::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UVec3::Clasp, args))));

        vector<uint32_t> comps;
        if (!VecUtils::ReadUintComponents(cx, argc, vp, 3, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();
        data->Value = {comps[0], comps[1], comps[2]};

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UVec3::JSGetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->Value.x);
        return true;
    }

    bool UVec3::JSGetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->Value.y);
        return true;
    }

    bool UVec3::JSGetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->Value.z);
        return true;
    }

    bool UVec3::JSSetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgUint32(cx, args, 0, data->Value.x))
        {
            JS_ReportErrorUTF8(cx, "x must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UVec3::JSSetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgUint32(cx, args, 0, data->Value.y))
        {
            JS_ReportErrorUTF8(cx, "y must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UVec3::JSSetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgUint32(cx, args, 0, data->Value.z))
        {
            JS_ReportErrorUTF8(cx, "z must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UVec3::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(target)->GetData();

        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, vector{data->Value.x, data->Value.y, data->Value.z}));

        args.rval().setObject(*arr);
        return true;
    }

    bool UVec3::JSGetZERO(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setObject(*Zero);
        return true;
    }

    bool UVec3::JSGetONE(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setObject(*One);
        return true;
    }

    void UVec3::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        Zero.init(cx, AsObject(Create(cx, {0u, 0u, 0u})));
        One.init(cx, AsObject(Create(cx, {1u, 1u, 1u})));
    }

    void UVec3::Dispose()
    {
        if (Zero) Zero.reset();
        if (One) One.reset();
    }

    bool UVec3::JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UVec3 this object");
            return false;
        }

        vector<uint32_t> comps;
        if (!VecUtils::ReadUintComponents(cx, argc, vp, 3, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();

        data->Value = {comps[0], comps[1], comps[2]};

        args.rval().setObject(*thisObj);
        return true;
    }

    // Helper to read operand as either scalar or UVec3; returns true on success.
    static bool ReadArithmeticOperand(JSContext* cx, const JS::Value& val, uvec3& out, bool& isScalar)
    {
        if (val.isNumber())
        {
            u32 s = static_cast<u32>(val.toNumber());
            out = uvec3{s, s, s};
            isScalar = true;
            return true;
        }
        if (val.isObject())
        {
            JS::RootedObject obj(cx, &val.toObject());
            if (JSHelper2::InstanceOf(cx, obj, UVec3::Proto))
            {
                auto* data = UVec3::FromObject(obj)->GetData();
                out = data->Value;
                isScalar = false;
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "UVec3 arithmetic operand must be a number or UVec3");
        return false;
    }

    bool UVec3::JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UVec3 this object");
            return false;
        }

        uvec3 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value += operand;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UVec3::JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UVec3 this object");
            return false;
        }

        uvec3 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value -= operand;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UVec3::JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UVec3 this object");
            return false;
        }

        uvec3 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value *= operand;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UVec3::JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UVec3 this object");
            return false;
        }

        uvec3 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        if (operand.x == 0u || operand.y == 0u || operand.z == 0u)
        {
            JS_ReportErrorUTF8(cx, "Division by zero");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value /= operand;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UVec3::JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UVec3 this object");
            return false;
        }

        uvec3 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        const u64 result = static_cast<u64>(data->Value.x) * operand.x + static_cast<u64>(data->Value.y) * operand.y +
                           static_cast<u64>(data->Value.z) * operand.z;
        args.rval().setNumber(static_cast<double>(result));
        return true;
    }

}