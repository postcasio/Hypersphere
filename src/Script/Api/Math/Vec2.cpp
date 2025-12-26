#include "Vec2.h"
#include "Vec3.h"
#include "VecUtils.h"
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void Vec2::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Vec2::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool Vec2::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    Vec2* Vec2::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        InitPrivateData(cx, obj);
        return inst;
    }

    Vec2* Vec2::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    Vec2* Vec2::Create(JSContext* cx, vec2 value)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        auto* wrapper = Create(cx, obj);
        wrapper->GetData()->Value = value;
        return wrapper;
    }

    bool Vec2::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Vec2::Clasp, args))));

        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 2, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();
        data->Value = {comps[0], comps[1]};

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec2::JSGetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.x);
        return true;
    }

    bool Vec2::JSGetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.y);
        return true;
    }

    bool Vec2::JSSetX(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool Vec2::JSSetY(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool Vec2::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(target)->GetData();

        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, vector{data->Value.x, data->Value.y}));

        args.rval().setObject(*arr);
        return true;
    }

    bool Vec2::JSGetZERO(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setObject(*Zero);
        return true;
    }

    bool Vec2::JSGetONE(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setObject(*One);
        return true;
    }

    void Vec2::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        Zero.init(cx, AsObject(Create(cx, {0.0f, 0.0f})));
        One.init(cx, AsObject(Create(cx, {1.0f, 1.0f})));
    }

    void Vec2::Dispose()
    {
        if (Zero) Zero.reset();
        if (One) One.reset();
    }

    bool Vec2::JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, target, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 2, comps)) return false;

        auto* data = FromObject(target)->GetData();

        data->Value = {comps[0], comps[1]};

        args.rval().setObject(*target);
        return true;
    }

    // Helper to read operand as either scalar or Vec2; returns true on success.
    static bool ReadArithmeticOperand(JSContext* cx, const JS::Value& val, vec2& out, bool& isScalar)
    {
        if (val.isNumber())
        {
            f32 s = static_cast<f32>(val.toNumber());
            out = vec2{s, s};
            isScalar = true;
            return true;
        }
        if (val.isObject())
        {
            JS::RootedObject obj(cx, &val.toObject());
            if (JSHelper2::InstanceOf(cx, obj, Vec2::Proto))
            {
                auto* data = Vec2::FromObject(obj)->GetData();
                out = data->Value;
                isScalar = false;
                return true;
            }
        }

        JS_ReportErrorUTF8(cx, "Vec2 arithmetic operand must be a number or Vec2");
        return false;
    }

    bool Vec2::JSFuncNormalize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value = glm::normalize(data->Value);

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec2::JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        vec2 operand{};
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

    bool Vec2::JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        vec2 operand{};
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

    bool Vec2::JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        vec2 operand{};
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

    bool Vec2::JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        vec2 operand{};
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

    bool Vec2::JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec2 this object");
            return false;
        }

        vec2 operand{};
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
