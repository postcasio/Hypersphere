#include "Vec3.h"
#include "Vec2.h"
#include "VecUtils.h"
#include <js/Array.h>
#include "Quat.h"

#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void Vec3::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Vec3::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool Vec3::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    Vec3* Vec3::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        InitPrivateData(cx, obj);
        return inst;
    }

    Vec3* Vec3::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    Vec3* Vec3::Create(JSContext* cx, vec3 value)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        auto* wrapper = Create(cx, obj);
        wrapper->GetData()->Value = value;
        return wrapper;
    }

    // Static property getters
    bool Vec3::JSGetZERO(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!Zero)
        {
            args.rval().setUndefined();
            return true;
        }
        args.rval().setObject(*Zero);
        return true;
    }

    bool Vec3::JSGetONE(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!One)
        {
            args.rval().setUndefined();
            return true;
        }
        args.rval().setObject(*One);
        return true;
    }

    bool Vec3::JSGetUP(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!Up)
        {
            args.rval().setUndefined();
            return true;
        }
        args.rval().setObject(*Up);
        return true;
    }

    bool Vec3::JSGetX_AXIS(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!XAxis)
        {
            args.rval().setUndefined();
            return true;
        }
        args.rval().setObject(*XAxis);
        return true;
    }

    bool Vec3::JSGetY_AXIS(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!YAxis)
        {
            args.rval().setUndefined();
            return true;
        }
        args.rval().setObject(*YAxis);
        return true;
    }

    bool Vec3::JSGetZ_AXIS(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!ZAxis)
        {
            args.rval().setUndefined();
            return true;
        }
        args.rval().setObject(*ZAxis);
        return true;
    }

    bool Vec3::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        // Allocate 'this' using constructor helper and initialize private data
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Vec3::Clasp, args))));

        std::vector<float> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 3, comps)) return false;
        auto* self = FromObject(thisObj);
        self->GetData()->Value = vec3{comps[0], comps[1], comps[2]};
        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool Vec3::JSGetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.x);
        return true;
    }

    bool Vec3::JSGetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.y);
        return true;
    }

    bool Vec3::JSGetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(data->Value.z);
        return true;
    }

    bool Vec3::JSSetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        return JSHelper2::ReadArgFloat(cx, args, 0, data->Value.x);
    }

    bool Vec3::JSSetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        return JSHelper2::ReadArgFloat(cx, args, 0, data->Value.y);
    }

    bool Vec3::JSSetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        return JSHelper2::ReadArgFloat(cx, args, 0, data->Value.z);
    }

    bool Vec3::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject target(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(target)->GetData();
        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, vector{data->Value.x, data->Value.y, data->Value.z}));
        args.rval().setObject(*arr);
        return true;
    }

    void Vec3::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        // Initialize class (static properties spec will reference getters for constants)
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Create persistent constant instances using Create(cx, value)
        Zero.init(cx, AsObject(Create(cx, vec3{0.0f, 0.0f, 0.0f})));
        One.init(cx, AsObject(Create(cx, vec3{1.0f, 1.0f, 1.0f})));
        Up.init(cx, AsObject(Create(cx, vec3{0.0f, 1.0f, 0.0f})));
        XAxis.init(cx, AsObject(Create(cx, vec3{1.0f, 0.0f, 0.0f})));
        YAxis.init(cx, AsObject(Create(cx, vec3{0.0f, 1.0f, 0.0f})));
        ZAxis.init(cx, AsObject(Create(cx, vec3{0.0f, 0.0f, 1.0f})));
    }

    void Vec3::Dispose()
    {
        if (Zero) Zero.reset();
        if (One) One.reset();
        if (Up) Up.reset();
        if (XAxis) XAxis.reset();
        if (YAxis) YAxis.reset();
        if (ZAxis) ZAxis.reset();
    }

    bool Vec3::JSFuncSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 3, comps)) return false;

        auto* data = FromObject(thisObj)->GetData();

        data->Value = {comps[0], comps[1], comps[2]};

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec3::JSFuncEulerAngles(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        JS::RootedObject quat(cx);
        if (!JSHelper2::ReadArgQuat(cx, args, 0, &quat))
        {
            JS_ReportErrorUTF8(cx, "quat must be a Quat object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        auto* qdata = Quat::FromObject(quat)->GetData();

        data->Value = glm::eulerAngles(qdata->Value);

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Vec3::JSFuncNormalize(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->Value = glm::normalize(data->Value);

        args.rval().setObject(*thisObj);
        return true;
    }

    // Helper to read operand as either scalar or Vec3; returns true on success.
    static bool ReadArithmeticOperand(JSContext* cx, const JS::Value& val, vec3& out, bool& isScalar)
    {
        if (val.isNumber())
        {
            f32 s = static_cast<f32>(val.toNumber());
            out = vec3{s, s, s};
            isScalar = true;
            return true;
        }
        if (val.isObject())
        {
            JS::RootedObject obj(cx, &val.toObject());
            if (JSHelper2::InstanceOf(cx, obj, Vec3::Proto))
            {
                auto* data = Vec3::FromObject(obj)->GetData();
                out = data->Value;
                isScalar = false;
                return true;
            }
        }

        JS_ReportErrorUTF8(cx, "Vec3 arithmetic operand must be a number or Vec3");
        return false;
    }

    bool Vec3::JSFuncAdd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vec3 operand{};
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

    bool Vec3::JSFuncSubtract(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vec3 operand{};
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

    bool Vec3::JSFuncMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vec3 operand{};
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

    bool Vec3::JSFuncDivide(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vec3 operand{};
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

    bool Vec3::JSFuncDot(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vec3 operand{};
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

    bool Vec3::JSFuncCross(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Vec3 this object");
            return false;
        }

        vec3 operand{};
        bool isScalar = false;
        if (!ReadArithmeticOperand(cx, args[0], operand, isScalar))
        {
            JS_ReportErrorUTF8(cx, "Invalid operand");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();

        data->Value = glm::cross(data->Value, operand);

        args.rval().setObject(*thisObj);
        return true;
    }
}
