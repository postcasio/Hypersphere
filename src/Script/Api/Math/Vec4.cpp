#include "Vec4.h"
#include "Vec2.h"
#include "VecUtils.h"
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void Vec4::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Vec4::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool Vec4::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    Vec4* Vec4::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        InitPrivateData(cx, obj);
        return inst;
    }

    Vec4* Vec4::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    Vec4* Vec4::Create(JSContext* cx, vec4 value)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        auto* wrapper = Create(cx, obj);
        wrapper->GetData()->Value = value;
        return wrapper;
    }

    bool Vec4::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Vec4::Clasp, args))));

        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 4, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();
        data->Value = {comps[0], comps[1], comps[2], comps[3]};

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec4::JSGetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.x);
        return true;
    }

    bool Vec4::JSGetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.y);
        return true;
    }

    bool Vec4::JSGetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.z);
        return true;
    }

    bool Vec4::JSGetW(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.w);
        return true;
    }

    bool Vec4::JSSetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Value.x))
        {
            JS_ReportErrorUTF8(cx, "x must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool Vec4::JSSetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Value.y))
        {
            JS_ReportErrorUTF8(cx, "y must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool Vec4::JSSetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Value.z))
        {
            JS_ReportErrorUTF8(cx, "z must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool Vec4::JSSetW(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Value.w))
        {
            JS_ReportErrorUTF8(cx, "w must be a number");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool Vec4::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(target)->GetData();
        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, vector{data->Value.x, data->Value.y, data->Value.z, data->Value.w}));
        args.rval().setObject(*arr);
        return true;
    }

    void Vec4::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        Zero.init(cx, AsObject(Create(cx, {0.0f, 0.0f, 0.0f, 0.0f})));
        One.init(cx, AsObject(Create(cx, {1.0f, 1.0f, 1.0f, 1.0f})));
    }

    void Vec4::Dispose()
    {
        if (Zero) Zero.reset();
        if (One) One.reset();
    }

    bool Vec4::JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());
        if (!target)
        {
            JS_ReportErrorUTF8(cx, "Vec4.set must be called as an instance method");
            return false;
        }
        if (argc == 0)
        {
            JS_ReportErrorUTF8(cx, "Vec4.set requires at least one argument");
            return false;
        }
        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 4, comps)) return false;
        auto* data = FromObject(target)->GetData();
        data->Value = {comps[0], comps[1], comps[2], comps[3]};
        args.rval().setObject(*target);
        return true;
    }

    // Helper to read operand as either scalar or Vec4; returns true on success.
    static bool ReadArithmeticOperand(JSContext* cx, const JS::Value& val, vec4& out, bool& isScalar)
    {
        if (val.isNumber())
        {
            f32 s = static_cast<f32>(val.toNumber());
            out = vec4{s, s, s, s};
            isScalar = true;
            return true;
        }
        if (val.isObject())
        {
            JS::RootedObject obj(cx, &val.toObject());
            if (JSHelper2::InstanceOf(cx, obj, Vec4::Proto))
            {
                auto* data = Vec4::FromObject(obj)->GetData();
                out = data->Value;
                isScalar = false;
                return true;
            }
        }

        JS_ReportErrorUTF8(cx, "Vec4 arithmetic operand must be a number or Vec4");
        return false;
    }

    bool Vec4::JSFuncNormalize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec4 this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value = glm::normalize(data->Value);

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec4::JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec4 this object");
            return false;
        }

        vec4 operand{};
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

    bool Vec4::JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec4 this object");
            return false;
        }

        vec4 operand{};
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

    bool Vec4::JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec4 this object");
            return false;
        }

        vec4 operand{};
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

    bool Vec4::JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec4 this object");
            return false;
        }

        vec4 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value /= operand;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec4::JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec4 this object");
            return false;
        }

        vec4 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(glm::dot(data->Value, operand));
        return true;
    }

}
