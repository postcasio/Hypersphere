#include "IVec4.h"
#include "IVec2.h"
#include "IVec3.h"
#include "VecUtils.h"
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api {

    void IVec4::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void IVec4::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool IVec4::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    IVec4* IVec4::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    IVec4* IVec4::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    IVec4* IVec4::Create(JSContext* cx, ivec4 value)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        auto* wrapper = Create(cx, obj);
        wrapper->GetData()->Value = value;
        return wrapper;
    }

    bool IVec4::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &IVec4::Clasp, args))));

        vector<i32> comps;
        if (!VecUtils::ReadIntComponents(cx, argc, vp, 4, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();
        data->Value = {comps[0], comps[1], comps[2], comps[3]};

        args.rval().setObject(*thisObj);
        return true;
    }

    bool IVec4::JSGetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(data->Value.x);
        return true;
    }

    bool IVec4::JSGetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(data->Value.y);
        return true;
    }

    bool IVec4::JSGetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(data->Value.z);
        return true;
    }

    bool IVec4::JSGetW(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(data->Value.w);
        return true;
    }

    bool IVec4::JSSetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Value.x))
        {
            JS_ReportErrorUTF8(cx, "x must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool IVec4::JSSetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Value.y))
        {
            JS_ReportErrorUTF8(cx, "y must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool IVec4::JSSetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Value.z))
        {
            JS_ReportErrorUTF8(cx, "z must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool IVec4::JSSetW(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Value.w))
        {
            JS_ReportErrorUTF8(cx, "w must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool IVec4::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(target)->GetData();

        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, vector{data->Value.x, data->Value.y, data->Value.z, data->Value.w}));

        args.rval().setObject(*arr);
        return true;
    }

    bool IVec4::JSGetZERO(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setObject(*Zero);
        return true;
    }

    bool IVec4::JSGetONE(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setObject(*One);
        return true;
    }

    void IVec4::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        Zero.init(cx, AsObject(Create(cx, {0, 0, 0, 0})));
        One.init(cx, AsObject(Create(cx, {1, 1, 1, 1})));
    }

    void IVec4::Dispose()
    {
        if (Zero) Zero.reset();
        if (One) One.reset();
    }

    bool IVec4::JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid IVec4 this object");
            return false;
        }

        vector<i32> comps;
        if (!VecUtils::ReadIntComponents(cx, argc, vp, 4, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();

        data->Value = {comps[0], comps[1], comps[2], comps[3]};

        args.rval().setObject(*thisObj);
        return true;
    }

    // Helper to read operand as either scalar or IVec4; returns true on success.
    static bool ReadArithmeticOperand(JSContext* cx, const JS::Value& val, ivec4& out, bool& isScalar)
    {
        if (val.isNumber())
        {
            i32 s = static_cast<i32>(val.toNumber());
            out = ivec4{s, s, s, s};
            isScalar = true;
            return true;
        }
        if (val.isObject())
        {
            JS::RootedObject obj(cx, &val.toObject());
            if (JSHelper2::InstanceOf(cx, obj, IVec4::Proto))
            {
                auto* data = IVec4::FromObject(obj)->GetData();
                out = data->Value;
                isScalar = false;
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "IVec4 arithmetic operand must be a number or IVec4");
        return false;
    }

    bool IVec4::JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid IVec4 this object");
            return false;
        }

        ivec4 operand{};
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

    bool IVec4::JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid IVec4 this object");
            return false;
        }

        ivec4 operand{};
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

    bool IVec4::JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid IVec4 this object");
            return false;
        }

        ivec4 operand{};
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

    bool IVec4::JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid IVec4 this object");
            return false;
        }

        ivec4 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        if (operand.x == 0 || operand.y == 0 || operand.z == 0 || operand.w == 0)
        {
            JS_ReportErrorUTF8(cx, "Division by zero");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value /= operand;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool IVec4::JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid IVec4 this object");
            return false;
        }

        ivec4 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        const i64 result = static_cast<i64>(data->Value.x) * operand.x + static_cast<i64>(data->Value.y) * operand.y +
                           static_cast<i64>(data->Value.z) * operand.z + static_cast<i64>(data->Value.w) * operand.w;
        args.rval().setNumber(static_cast<double>(result));
        return true;
    }

}

